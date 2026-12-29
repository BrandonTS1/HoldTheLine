package main

import (
	"crypto/rand"
	"encoding/json"
	"flag"
	"fmt"
	"io"
	"log"
	"math/big"
	"net"
	"net/url"
	"os"
	"os/signal"
	"path/filepath"
	"strings"
	"sync"
	"syscall"
	"time"

	"github.com/gorilla/websocket"
	"github.com/pion/webrtc/v4"
	"golang.org/x/sys/windows"
)

const (
	peerHost     = "0.peerjs.com"
	peerKey      = "peerjs"
	peerVersion  = "1.5.4"
	idPrefix     = "htl"
	codeAlphabet = "23456789ABCDEFGHJKMNPQRSTUVWXYZ"
	codeLength   = 6
	maxPacket    = 65535
)

type statusFile struct {
	path string
	mu   sync.Mutex
}

func (s *statusFile) write(state, code, errText string) {
	if s.path == "" {
		return
	}
	s.mu.Lock()
	defer s.mu.Unlock()
	_ = os.MkdirAll(filepath.Dir(s.path), 0755)
	body := fmt.Sprintf("state=%s\ncode=%s\nerror=%s\n", state, code, strings.ReplaceAll(errText, "\n", " "))
	_ = os.WriteFile(s.path, []byte(body), 0644)
}

type signalMsg struct {
	Type    string          `json:"type"`
	Src     string          `json:"src,omitempty"`
	Dst     string          `json:"dst,omitempty"`
	Payload json.RawMessage `json:"payload,omitempty"`
}

type sdpBlob struct {
	Type string `json:"type"`
	SDP  string `json:"sdp"`
}

type offerPayload struct {
	SDP           sdpBlob `json:"sdp"`
	Type          string  `json:"type"`
	ConnectionID  string  `json:"connectionId"`
	Label         string  `json:"label"`
	Reliable      bool    `json:"reliable"`
	Serialization string  `json:"serialization"`
	Metadata      any     `json:"metadata,omitempty"`
}

type answerPayload struct {
	SDP          sdpBlob `json:"sdp"`
	Type         string  `json:"type"`
	ConnectionID string  `json:"connectionId"`
}

type iceBlob struct {
	Candidate     string  `json:"candidate"`
	SDPMid        *string `json:"sdpMid"`
	SDPMLineIndex *uint16 `json:"sdpMLineIndex"`
}

type candidatePayload struct {
	Candidate    iceBlob `json:"candidate"`
	Type         string  `json:"type"`
	ConnectionID string  `json:"connectionId"`
}

type peerLink struct {
	id           string
	token        string
	conn         *websocket.Conn
	writeMu      sync.Mutex
	opened       chan struct{}
	openOnce     sync.Once
	closed       chan struct{}
	closeOnce    sync.Once
	inbox        chan signalMsg
	idTaken      chan struct{}
	idTakenOnce  sync.Once
}

func randomToken() string {
	buf := make([]byte, 16)
	_, _ = rand.Read(buf)
	return fmt.Sprintf("%x", buf)
}

func randomCode() string {
	out := make([]byte, codeLength)
	alpha := big.NewInt(int64(len(codeAlphabet)))
	for i := 0; i < codeLength; i++ {
		n, err := rand.Int(rand.Reader, alpha)
		if err != nil {
			out[i] = codeAlphabet[i%len(codeAlphabet)]
			continue
		}
		out[i] = codeAlphabet[n.Int64()]
	}
	return string(out)
}

func normalizeCode(raw string) string {
	clean := strings.ToUpper(strings.TrimSpace(raw))
	clean = strings.ReplaceAll(clean, "-", "")
	clean = strings.ReplaceAll(clean, " ", "")
	clean = strings.TrimPrefix(clean, "HTL")
	return clean
}

func peerIDForCode(code string) string {
	return idPrefix + strings.ToLower(code)
}

func iceConfig() webrtc.Configuration {
	return webrtc.Configuration{
		ICEServers: []webrtc.ICEServer{
			{URLs: []string{"stun:stun.l.google.com:19302"}},
			{
				URLs: []string{
					"turn:eu-0.turn.peerjs.com:3478",
					"turn:us-0.turn.peerjs.com:3478",
				},
				Username:   "peerjs",
				Credential: "peerjsp",
			},
		},
	}
}

func connectPeer(id string) (*peerLink, error) {
	token := randomToken()
	q := url.Values{}
	q.Set("key", peerKey)
	q.Set("id", id)
	q.Set("token", token)
	q.Set("version", peerVersion)
	wsURL := "wss://" + peerHost + "/peerjs?" + q.Encode()

	dialer := websocket.Dialer{HandshakeTimeout: 12 * time.Second}
	conn, _, err := dialer.Dial(wsURL, nil)
	if err != nil {
		return nil, fmt.Errorf("could not reach PeerJS signaling: %w", err)
	}

	link := &peerLink{
		id:      id,
		token:   token,
		conn:    conn,
		opened:  make(chan struct{}),
		closed:  make(chan struct{}),
		inbox:   make(chan signalMsg, 64),
		idTaken: make(chan struct{}),
	}

	go link.readLoop()
	go link.heartbeat()

	select {
	case <-link.opened:
		return link, nil
	case <-link.idTaken:
		link.close()
		return nil, fmt.Errorf("id-taken")
	case <-link.closed:
		return nil, fmt.Errorf("PeerJS signaling closed before OPEN")
	case <-time.After(12 * time.Second):
		link.close()
		return nil, fmt.Errorf("PeerJS signaling timed out")
	}
}

func (p *peerLink) readLoop() {
	defer p.close()
	for {
		_, data, err := p.conn.ReadMessage()
		if err != nil {
			return
		}
		var msg signalMsg
		if err := json.Unmarshal(data, &msg); err != nil {
			continue
		}
		switch msg.Type {
		case "OPEN":
			p.openOnce.Do(func() { close(p.opened) })
		case "ID-TAKEN":
			p.idTakenOnce.Do(func() { close(p.idTaken) })
			return
		case "HEARTBEAT":
		case "ERROR":
			log.Printf("PeerJS error: %s", string(data))
		default:
			select {
			case p.inbox <- msg:
			default:
				log.Printf("dropping signaling message %s", msg.Type)
			}
		}
	}
}

func (p *peerLink) heartbeat() {
	ticker := time.NewTicker(5 * time.Second)
	defer ticker.Stop()
	for {
		select {
		case <-p.closed:
			return
		case <-ticker.C:
			_ = p.send(map[string]any{"type": "HEARTBEAT"})
		}
	}
}

func (p *peerLink) send(v any) error {
	p.writeMu.Lock()
	defer p.writeMu.Unlock()
	if p.conn == nil {
		return fmt.Errorf("socket closed")
	}
	return p.conn.WriteJSON(v)
}

func (p *peerLink) close() {
	p.closeOnce.Do(func() {
		close(p.closed)
		if p.conn != nil {
			_ = p.conn.Close()
		}
	})
}

type tunnel struct {
	mode       string
	gameAddr   *net.UDPAddr
	udp        *net.UDPConn
	clientAddr *net.UDPAddr
	clientMu   sync.Mutex
	pc         *webrtc.PeerConnection
	dc         *webrtc.DataChannel
	dcMu       sync.Mutex
	ready      chan struct{}
	readyOnce  sync.Once
	pendingICE []webrtc.ICECandidateInit
	iceMu      sync.Mutex
	remoteSet  bool
	connID     string
	remoteID   string
	link       *peerLink
	status     *statusFile
	code       string
}

func newPeerConnection() (*webrtc.PeerConnection, error) {
	return webrtc.NewPeerConnection(iceConfig())
}

func (t *tunnel) markReady() {
	t.readyOnce.Do(func() { close(t.ready) })
	t.status.write("connected", t.code, "")
}

func (t *tunnel) attachDataChannel(dc *webrtc.DataChannel) {
	t.dcMu.Lock()
	t.dc = dc
	t.dcMu.Unlock()

	dc.OnOpen(func() {
		log.Printf("data channel open")
		t.markReady()
	})
	dc.OnClose(func() {
		log.Printf("data channel closed")
	})
	dc.OnMessage(func(msg webrtc.DataChannelMessage) {
		if len(msg.Data) == 0 || t.udp == nil {
			return
		}
		if t.mode == "host" {
			_, _ = t.udp.WriteToUDP(msg.Data, t.gameAddr)
			return
		}
		t.clientMu.Lock()
		addr := t.clientAddr
		t.clientMu.Unlock()
		if addr != nil {
			_, _ = t.udp.WriteToUDP(msg.Data, addr)
		}
	})
}

func (t *tunnel) sendUDPOverDC(payload []byte) {
	t.dcMu.Lock()
	dc := t.dc
	t.dcMu.Unlock()
	if dc == nil || dc.ReadyState() != webrtc.DataChannelStateOpen {
		return
	}
	_ = dc.Send(payload)
}

func (t *tunnel) pumpUDP() {
	buf := make([]byte, maxPacket)
	for {
		n, addr, err := t.udp.ReadFromUDP(buf)
		if err != nil {
			return
		}
		if n <= 0 {
			continue
		}
		if t.mode == "join" {
			t.clientMu.Lock()
			t.clientAddr = addr
			t.clientMu.Unlock()
		}
		packet := make([]byte, n)
		copy(packet, buf[:n])
		t.sendUDPOverDC(packet)
	}
}

func (t *tunnel) sendCandidate(c *webrtc.ICECandidate) {
	if c == nil || t.link == nil {
		return
	}
	init := c.ToJSON()
	payload := candidatePayload{
		Candidate: iceBlob{
			Candidate:     init.Candidate,
			SDPMid:        init.SDPMid,
			SDPMLineIndex: init.SDPMLineIndex,
		},
		Type:         "data",
		ConnectionID: t.connID,
	}
	raw, _ := json.Marshal(payload)
	_ = t.link.send(signalMsg{Type: "CANDIDATE", Dst: t.remoteID, Payload: raw})
}

func (t *tunnel) addCandidate(payload candidatePayload) {
	init := webrtc.ICECandidateInit{
		Candidate:     payload.Candidate.Candidate,
		SDPMid:        payload.Candidate.SDPMid,
		SDPMLineIndex: payload.Candidate.SDPMLineIndex,
	}
	t.iceMu.Lock()
	defer t.iceMu.Unlock()
	if !t.remoteSet || t.pc == nil {
		t.pendingICE = append(t.pendingICE, init)
		return
	}
	if err := t.pc.AddICECandidate(init); err != nil {
		log.Printf("add ice: %v", err)
	}
}

func (t *tunnel) flushCandidates() {
	t.iceMu.Lock()
	defer t.iceMu.Unlock()
	t.remoteSet = true
	for _, cand := range t.pendingICE {
		if err := t.pc.AddICECandidate(cand); err != nil {
			log.Printf("flush ice: %v", err)
		}
	}
	t.pendingICE = nil
}

func (t *tunnel) watchICE() {
	t.pc.OnICECandidate(func(c *webrtc.ICECandidate) {
		t.sendCandidate(c)
	})
	t.pc.OnICEConnectionStateChange(func(state webrtc.ICEConnectionState) {
		log.Printf("ICE state %s", state.String())
		if state == webrtc.ICEConnectionStateFailed {
			t.status.write("error", t.code, "Could not connect through NAT. Try another network or a phone hotspot.")
		}
	})
}

func (t *tunnel) handleOffer(src string, payload offerPayload) error {
	t.remoteID = src
	t.connID = payload.ConnectionID
	pc, err := newPeerConnection()
	if err != nil {
		return err
	}
	t.pc = pc
	t.watchICE()
	pc.OnDataChannel(func(dc *webrtc.DataChannel) {
		t.attachDataChannel(dc)
	})

	offer := webrtc.SessionDescription{Type: webrtc.SDPTypeOffer, SDP: payload.SDP.SDP}
	if err := pc.SetRemoteDescription(offer); err != nil {
		return err
	}
	t.flushCandidates()
	answer, err := pc.CreateAnswer(nil)
	if err != nil {
		return err
	}
	if err := pc.SetLocalDescription(answer); err != nil {
		return err
	}
	raw, _ := json.Marshal(answerPayload{
		SDP:          sdpBlob{Type: answer.Type.String(), SDP: answer.SDP},
		Type:         "data",
		ConnectionID: t.connID,
	})
	return t.link.send(signalMsg{Type: "ANSWER", Dst: src, Payload: raw})
}

func (t *tunnel) startJoinOffer(remoteID string) error {
	t.remoteID = remoteID
	t.connID = "dc_" + randomToken()[:12]
	pc, err := newPeerConnection()
	if err != nil {
		return err
	}
	t.pc = pc
	t.watchICE()

	ordered := false
	maxRetransmits := uint16(0)
	dc, err := pc.CreateDataChannel("htl-udp", &webrtc.DataChannelInit{
		Ordered:        &ordered,
		MaxRetransmits: &maxRetransmits,
	})
	if err != nil {
		return err
	}
	t.attachDataChannel(dc)

	offer, err := pc.CreateOffer(nil)
	if err != nil {
		return err
	}
	if err := pc.SetLocalDescription(offer); err != nil {
		return err
	}
	raw, _ := json.Marshal(offerPayload{
		SDP:           sdpBlob{Type: offer.Type.String(), SDP: offer.SDP},
		Type:          "data",
		ConnectionID:  t.connID,
		Label:         "htl-udp",
		Reliable:      false,
		Serialization: "raw",
	})
	return t.link.send(signalMsg{Type: "OFFER", Dst: remoteID, Payload: raw})
}

func (t *tunnel) handleAnswer(payload answerPayload) error {
	if t.pc == nil {
		return fmt.Errorf("no peer connection")
	}
	answer := webrtc.SessionDescription{Type: webrtc.SDPTypeAnswer, SDP: payload.SDP.SDP}
	if err := t.pc.SetRemoteDescription(answer); err != nil {
		return err
	}
	t.flushCandidates()
	return nil
}

func (t *tunnel) signalingLoop() {
	for {
		select {
		case <-t.link.closed:
			return
		case msg := <-t.link.inbox:
			switch msg.Type {
			case "OFFER":
				var payload offerPayload
				if err := json.Unmarshal(msg.Payload, &payload); err != nil {
					log.Printf("bad offer: %v", err)
					continue
				}
				if err := t.handleOffer(msg.Src, payload); err != nil {
					log.Printf("handle offer: %v", err)
					t.status.write("error", t.code, "Failed to answer the joining player.")
				}
			case "ANSWER":
				var payload answerPayload
				if err := json.Unmarshal(msg.Payload, &payload); err != nil {
					log.Printf("bad answer: %v", err)
					continue
				}
				if err := t.handleAnswer(payload); err != nil {
					log.Printf("handle answer: %v", err)
					t.status.write("error", t.code, "Host answered, but the peer connection failed.")
				}
			case "CANDIDATE":
				var payload candidatePayload
				if err := json.Unmarshal(msg.Payload, &payload); err != nil {
					continue
				}
				t.addCandidate(payload)
			case "EXPIRE":
				t.status.write("error", t.code, "No host is waiting with that room code.")
			case "LEAVE":
				log.Printf("remote peer left")
			}
		}
	}
}

func watchParent(pid int, stop chan struct{}) {
	if pid <= 0 {
		return
	}
	go func() {
		handle, err := windows.OpenProcess(windows.PROCESS_QUERY_LIMITED_INFORMATION, false, uint32(pid))
		if err != nil {
			return
		}
		defer windows.CloseHandle(handle)
		for {
			select {
			case <-stop:
				return
			default:
			}
			var code uint32
			if err := windows.GetExitCodeProcess(handle, &code); err != nil || code != 259 {
				os.Exit(0)
			}
			time.Sleep(1500 * time.Millisecond)
		}
	}()
}

func setupLog(path string) {
	if path == "" {
		return
	}
	_ = os.MkdirAll(filepath.Dir(path), 0755)
	f, err := os.OpenFile(path, os.O_CREATE|os.O_WRONLY|os.O_APPEND, 0644)
	if err != nil {
		return
	}
	log.SetOutput(io.MultiWriter(f, os.Stdout))
}

func runHost(status *statusFile, gamePort int) error {
	gameAddr, err := net.ResolveUDPAddr("udp", fmt.Sprintf("127.0.0.1:%d", gamePort))
	if err != nil {
		return err
	}
	udp, err := net.ListenUDP("udp", &net.UDPAddr{IP: net.ParseIP("127.0.0.1"), Port: 0})
	if err != nil {
		return err
	}

	var link *peerLink
	var code string
	for attempt := 0; attempt < 8; attempt++ {
		code = randomCode()
		status.write("starting", code, "")
		link, err = connectPeer(peerIDForCode(code))
		if err == nil {
			break
		}
		if err.Error() != "id-taken" {
			status.write("error", "", err.Error())
			return err
		}
	}
	if link == nil {
		err := fmt.Errorf("could not reserve a PeerJS room code")
		status.write("error", "", err.Error())
		return err
	}

	t := &tunnel{
		mode:     "host",
		gameAddr: gameAddr,
		udp:      udp,
		ready:    make(chan struct{}),
		link:     link,
		status:   status,
		code:     code,
	}
	status.write("waiting", code, "")
	log.Printf("hosting room %s as %s", code, link.id)
	go t.pumpUDP()
	t.signalingLoop()
	return nil
}

func runJoin(status *statusFile, code string, listenPort int) error {
	code = normalizeCode(code)
	if len(code) != codeLength {
		err := fmt.Errorf("room code must be 6 characters")
		status.write("error", code, err.Error())
		return err
	}
	listenAddr, err := net.ResolveUDPAddr("udp", fmt.Sprintf("127.0.0.1:%d", listenPort))
	if err != nil {
		return err
	}
	udp, err := net.ListenUDP("udp", listenAddr)
	if err != nil {
		status.write("error", code, "Could not open the local join port.")
		return err
	}

	localID := "htljoin" + randomToken()[:10]
	link, err := connectPeer(localID)
	if err != nil {
		status.write("error", code, err.Error())
		return err
	}

	t := &tunnel{
		mode:   "join",
		udp:    udp,
		ready:  make(chan struct{}),
		link:   link,
		status: status,
		code:   code,
	}
	status.write("connecting", code, "")
	go t.pumpUDP()
	go t.signalingLoop()

	if err := t.startJoinOffer(peerIDForCode(code)); err != nil {
		status.write("error", code, err.Error())
		return err
	}

	select {
	case <-t.ready:
		log.Printf("joined room %s", code)
		select {}
	case <-link.closed:
		status.write("error", code, "Lost PeerJS signaling while joining.")
		return fmt.Errorf("signaling closed")
	case <-time.After(25 * time.Second):
		status.write("error", code, "Join timed out. Check the room code and that the host is waiting.")
		return fmt.Errorf("join timeout")
	}
}

func main() {
	mode := flag.String("mode", "", "host or join")
	code := flag.String("code", "", "room code for join")
	statusPath := flag.String("status", "", "status file path")
	logPath := flag.String("log", "", "log file path")
	gamePort := flag.Int("game-port", 7777, "host Unreal listen port")
	listenPort := flag.Int("listen-port", 17777, "local UDP port for the joining game")
	parentPID := flag.Int("parent-pid", 0, "exit when this process exits")
	flag.Parse()

	setupLog(*logPath)
	status := &statusFile{path: *statusPath}
	stop := make(chan struct{})
	watchParent(*parentPID, stop)

	sig := make(chan os.Signal, 1)
	signal.Notify(sig, os.Interrupt, syscall.SIGTERM)
	go func() {
		<-sig
		os.Exit(0)
	}()

	var err error
	switch strings.ToLower(*mode) {
	case "host":
		err = runHost(status, *gamePort)
	case "join":
		err = runJoin(status, *code, *listenPort)
	default:
		err = fmt.Errorf("usage: HoldTheLineRelay.exe --mode host|join")
	}
	if err != nil {
		log.Printf("relay stopped: %v", err)
		os.Exit(1)
	}
}
