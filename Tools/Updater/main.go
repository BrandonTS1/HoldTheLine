package main

import (
	"archive/zip"
	"flag"
	"fmt"
	"io"
	"net/http"
	"os"
	"path"
	"path/filepath"
	"strings"
	"syscall"
	"time"
	"unsafe"
)

const userAgent = "HoldTheLine-Updater"

func main() {
	pid := flag.Int("pid", 0, "game process id to wait for")
	zipURL := flag.String("zip-url", "", "release zip download url")
	dest := flag.String("dest", "", "install folder to update")
	launch := flag.String("launch", "HoldTheLine.exe", "game executable to relaunch")
	statusPath := flag.String("status", "", "status file path")
	version := flag.String("version", "", "version being installed")
	flag.Parse()

	writeStatus(*statusPath, "Downloading...")
	if *zipURL == "" || *dest == "" {
		writeStatus(*statusPath, "Failed: updater is missing the download path.")
		os.Exit(1)
	}

	workDir, err := os.MkdirTemp("", "HoldTheLineUpdate-*")
	if err != nil {
		writeStatus(*statusPath, "Failed: could not create a temp folder.")
		os.Exit(1)
	}
	defer os.RemoveAll(workDir)

	zipPath := filepath.Join(workDir, "HoldTheLine-Windows.zip")
	if err := downloadFile(*zipURL, zipPath, *statusPath); err != nil {
		writeStatus(*statusPath, "Failed: "+err.Error())
		os.Exit(1)
	}

	writeStatus(*statusPath, "Restart needed")
	if *pid > 0 {
		waitForPid(*pid)
	}
	time.Sleep(800 * time.Millisecond)
	stopInstallProcesses(*dest)

	extractDir := filepath.Join(workDir, "extract")
	if err := unzip(zipPath, extractDir); err != nil {
		writeStatus(*statusPath, "Failed: could not unpack the update.")
		relaunch(*dest, *launch)
		os.Exit(1)
	}

	sourceRoot := findPayloadRoot(extractDir)
	stopInstallProcesses(*dest)
	if err := copyTree(sourceRoot, *dest); err != nil {
		writeStatus(*statusPath, "Failed: could not replace the old files.")
		relaunch(*dest, *launch)
		os.Exit(1)
	}

	if strings.TrimSpace(*version) != "" {
		if err := os.WriteFile(filepath.Join(*dest, "version.txt"), []byte(strings.TrimSpace(*version)+"\n"), 0644); err != nil {
			writeStatus(*statusPath, "Failed: could not replace the old files.")
			relaunch(*dest, *launch)
			os.Exit(1)
		}
	}
	if err := verifyInstall(*dest, *version); err != nil {
		writeStatus(*statusPath, "Failed: "+err.Error())
		relaunch(*dest, *launch)
		os.Exit(1)
	}

	writeStatus(*statusPath, "Restart needed")
	relaunch(*dest, *launch)
}

func writeStatus(path, text string) {
	if path == "" {
		return
	}
	_ = os.MkdirAll(filepath.Dir(path), 0755)
	_ = os.WriteFile(path, []byte(text+"\n"), 0644)
}

func downloadFile(url, dest, statusPath string) error {
	client := &http.Client{Timeout: 0}
	req, err := http.NewRequest(http.MethodGet, url, nil)
	if err != nil {
		return fmt.Errorf("bad download URL")
	}
	req.Header.Set("User-Agent", userAgent)
	resp, err := client.Do(req)
	if err != nil {
		return fmt.Errorf("could not reach GitHub")
	}
	defer resp.Body.Close()
	if resp.StatusCode < 200 || resp.StatusCode >= 300 {
		return fmt.Errorf("GitHub download failed (%d)", resp.StatusCode)
	}

	out, err := os.Create(dest)
	if err != nil {
		return fmt.Errorf("could not save the download")
	}
	defer out.Close()

	var written int64
	buf := make([]byte, 256*1024)
	lastWrite := time.Now()
	for {
		n, readErr := resp.Body.Read(buf)
		if n > 0 {
			if _, err := out.Write(buf[:n]); err != nil {
				return fmt.Errorf("could not save the download")
			}
			written += int64(n)
			if time.Since(lastWrite) > 250*time.Millisecond {
				if resp.ContentLength > 0 {
					pct := int(written * 100 / resp.ContentLength)
					writeStatus(statusPath, fmt.Sprintf("Downloading... %d%%", pct))
				} else {
					writeStatus(statusPath, fmt.Sprintf("Downloading... %d MB", written/(1024*1024)))
				}
				lastWrite = time.Now()
			}
		}
		if readErr == io.EOF {
			break
		}
		if readErr != nil {
			return fmt.Errorf("download interrupted")
		}
	}
	writeStatus(statusPath, "Downloading... 100%")
	return nil
}

func waitForPid(pid int) {
	kernel32 := syscall.NewLazyDLL("kernel32.dll")
	openProcess := kernel32.NewProc("OpenProcess")
	waitForSingleObject := kernel32.NewProc("WaitForSingleObject")
	closeHandle := kernel32.NewProc("CloseHandle")
	const synchronize = 0x00100000
	handle, _, _ := openProcess.Call(synchronize, 0, uintptr(pid))
	if handle == 0 {
		return
	}
	defer closeHandle.Call(handle)
	waitForSingleObject.Call(handle, 0xFFFFFFFF)
}

func unzip(zipPath, dest string) error {
	reader, err := zip.OpenReader(zipPath)
	if err != nil {
		return err
	}
	defer reader.Close()

	for _, file := range reader.File {
		name, isDir, ok := zipEntryName(file)
		if !ok {
			continue
		}
		target := filepath.Join(dest, filepath.FromSlash(name))
		cleanDest := filepath.Clean(dest)
		if target != cleanDest && !strings.HasPrefix(target, cleanDest+string(os.PathSeparator)) {
			continue
		}
		if isDir {
			if err := os.MkdirAll(target, 0755); err != nil {
				return err
			}
			continue
		}
		if err := os.MkdirAll(filepath.Dir(target), 0755); err != nil {
			return err
		}
		if err := writeZipFile(file, target); err != nil {
			return err
		}
	}
	return nil
}

func zipEntryName(file *zip.File) (string, bool, bool) {
	raw := strings.ReplaceAll(file.Name, "\\", "/")
	isDir := file.FileInfo().IsDir() || strings.HasSuffix(raw, "/")
	raw = strings.TrimSuffix(raw, "/")
	name := path.Clean(raw)
	if name == "." || name == ".." || strings.HasPrefix(name, "../") {
		return "", false, false
	}
	return name, isDir, true
}

func writeZipFile(file *zip.File, target string) error {
	in, err := file.Open()
	if err != nil {
		return err
	}
	defer in.Close()
	out, err := os.OpenFile(target, os.O_CREATE|os.O_WRONLY|os.O_TRUNC, file.Mode())
	if err != nil {
		return err
	}
	defer out.Close()
	_, err = io.Copy(out, in)
	return err
}

func findPayloadRoot(extractDir string) string {
	entries, err := os.ReadDir(extractDir)
	if err != nil {
		return extractDir
	}
	if len(entries) == 1 && entries[0].IsDir() {
		nested := filepath.Join(extractDir, entries[0].Name())
		if fileExists(filepath.Join(nested, "HoldTheLine.exe")) || fileExists(filepath.Join(nested, "HoldTheLine")) {
			return nested
		}
	}
	return extractDir
}

func copyTree(source, dest string) error {
	return filepath.Walk(source, func(path string, info os.FileInfo, err error) error {
		if err != nil {
			return err
		}
		rel, err := filepath.Rel(source, path)
		if err != nil {
			return err
		}
		if rel == "." {
			return nil
		}
		if shouldSkip(rel) {
			if info.IsDir() {
				return filepath.SkipDir
			}
			return nil
		}
		target := filepath.Join(dest, rel)
		if info.IsDir() {
			return ensureDir(target)
		}
		if err := ensureDir(filepath.Dir(target)); err != nil {
			return err
		}
		if samePath(target, currentExecutable()) {
			return nil
		}
		if err := replaceFile(path, target); err != nil {
			return fmt.Errorf("%s: %w", rel, err)
		}
		return nil
	})
}

func currentExecutable() string {
	exe, err := os.Executable()
	if err != nil {
		return ""
	}
	return exe
}

func samePath(a, b string) bool {
	if a == "" || b == "" {
		return false
	}
	return strings.EqualFold(filepath.Clean(a), filepath.Clean(b))
}

func ensureDir(path string) error {
	info, err := os.Stat(path)
	if err == nil && !info.IsDir() {
		_ = os.Chmod(path, 0666)
		if err := os.Remove(path); err != nil {
			return err
		}
	}
	return os.MkdirAll(path, 0755)
}

func verifyInstall(dest, version string) error {
	if !fileExists(filepath.Join(dest, "HoldTheLine.exe")) {
		return fmt.Errorf("HoldTheLine.exe is missing after the update.")
	}
	body, err := os.ReadFile(filepath.Join(dest, "version.txt"))
	if err != nil {
		return fmt.Errorf("version.txt is missing after the update.")
	}
	got := strings.TrimSpace(string(body))
	want := strings.TrimSpace(version)
	if want != "" && got != want {
		return fmt.Errorf("version.txt is %s after the update.", got)
	}
	if got == "" {
		return fmt.Errorf("version.txt is empty after the update.")
	}
	return nil
}

func shouldSkip(rel string) bool {
	normalized := strings.ReplaceAll(rel, "\\", "/")
	lower := strings.ToLower(normalized)
	if lower == "saved" || strings.HasPrefix(lower, "saved/") {
		return true
	}
	if lower == "holdtheline/saved" || strings.HasPrefix(lower, "holdtheline/saved/") {
		return true
	}
	if lower == "engine/saved" || strings.HasPrefix(lower, "engine/saved/") {
		return true
	}
	return false
}

func replaceFile(source, dest string) error {
	in, err := os.Open(source)
	if err != nil {
		return err
	}
	defer in.Close()

	if info, err := os.Stat(dest); err == nil && info.IsDir() {
		if err := os.RemoveAll(dest); err != nil {
			return err
		}
	}

	tmp := dest + ".updating"
	out, err := os.OpenFile(tmp, os.O_CREATE|os.O_WRONLY|os.O_TRUNC, 0644)
	if err != nil {
		return err
	}
	if _, err := io.Copy(out, in); err != nil {
		out.Close()
		_ = os.Remove(tmp)
		return err
	}
	if err := out.Close(); err != nil {
		_ = os.Remove(tmp)
		return err
	}

	var lastErr error
	for i := 0; i < 40; i++ {
		if err := os.Rename(tmp, dest); err == nil {
			return nil
		} else {
			lastErr = err
		}
		_ = os.Chmod(dest, 0666)
		_ = os.Remove(dest)
		if err := os.Rename(tmp, dest); err == nil {
			return nil
		} else {
			lastErr = err
		}
		time.Sleep(250 * time.Millisecond)
	}
	_ = os.Remove(tmp)
	return lastErr
}

func stopInstallProcesses(dest string) {
	destClean := strings.ToLower(filepath.Clean(dest))
	if destClean == "" {
		return
	}
	prefix := destClean
	if !strings.HasSuffix(prefix, string(os.PathSeparator)) {
		prefix += string(os.PathSeparator)
	}

	self := uint32(os.Getpid())
	kernel32 := syscall.NewLazyDLL("kernel32.dll")
	createSnapshot := kernel32.NewProc("CreateToolhelp32Snapshot")
	process32First := kernel32.NewProc("Process32FirstW")
	process32Next := kernel32.NewProc("Process32NextW")
	openProcess := kernel32.NewProc("OpenProcess")
	queryFullProcessImageName := kernel32.NewProc("QueryFullProcessImageNameW")
	terminateProcess := kernel32.NewProc("TerminateProcess")
	closeHandle := kernel32.NewProc("CloseHandle")

	const (
		th32csSnapProcess              = 0x00000002
		processTerminate               = 0x0001
		processQueryLimitedInformation = 0x1000
	)

	type processEntry32 struct {
		Size            uint32
		CntUsage        uint32
		ProcessID       uint32
		DefaultHeapID   uintptr
		ModuleID        uint32
		CntThreads      uint32
		ParentProcessID uint32
		PriClassBase    int32
		Flags           uint32
		ExeFile         [260]uint16
	}

	snapshot, _, _ := createSnapshot.Call(th32csSnapProcess, 0)
	if snapshot == 0 || snapshot == uintptr(syscall.InvalidHandle) {
		return
	}
	defer closeHandle.Call(snapshot)

	var entry processEntry32
	entry.Size = uint32(unsafe.Sizeof(entry))
	ret, _, _ := process32First.Call(snapshot, uintptr(unsafe.Pointer(&entry)))
	for ret != 0 {
		pid := entry.ProcessID
		if pid != 0 && pid != self {
			handle, _, _ := openProcess.Call(processQueryLimitedInformation|processTerminate, 0, uintptr(pid))
			if handle != 0 {
				buf := make([]uint16, 32768)
				size := uint32(len(buf))
				ok, _, _ := queryFullProcessImageName.Call(handle, 0, uintptr(unsafe.Pointer(&buf[0])), uintptr(unsafe.Pointer(&size)))
				if ok != 0 {
					image := strings.ToLower(syscall.UTF16ToString(buf[:size]))
					if image == destClean || strings.HasPrefix(image, prefix) {
						_, _, _ = terminateProcess.Call(handle, 1)
					}
				}
				closeHandle.Call(handle)
			}
		}
		entry.Size = uint32(unsafe.Sizeof(entry))
		ret, _, _ = process32Next.Call(snapshot, uintptr(unsafe.Pointer(&entry)))
	}

	deadline := time.Now().Add(8 * time.Second)
	for time.Now().Before(deadline) {
		if !installProcessRunning(destClean, prefix, self) {
			return
		}
		time.Sleep(200 * time.Millisecond)
	}
}

func installProcessRunning(destClean, prefix string, self uint32) bool {
	kernel32 := syscall.NewLazyDLL("kernel32.dll")
	createSnapshot := kernel32.NewProc("CreateToolhelp32Snapshot")
	process32First := kernel32.NewProc("Process32FirstW")
	process32Next := kernel32.NewProc("Process32NextW")
	openProcess := kernel32.NewProc("OpenProcess")
	queryFullProcessImageName := kernel32.NewProc("QueryFullProcessImageNameW")
	closeHandle := kernel32.NewProc("CloseHandle")

	const (
		th32csSnapProcess              = 0x00000002
		processQueryLimitedInformation = 0x1000
	)

	type processEntry32 struct {
		Size            uint32
		CntUsage        uint32
		ProcessID       uint32
		DefaultHeapID   uintptr
		ModuleID        uint32
		CntThreads      uint32
		ParentProcessID uint32
		PriClassBase    int32
		Flags           uint32
		ExeFile         [260]uint16
	}

	snapshot, _, _ := createSnapshot.Call(th32csSnapProcess, 0)
	if snapshot == 0 || snapshot == uintptr(syscall.InvalidHandle) {
		return false
	}
	defer closeHandle.Call(snapshot)

	var entry processEntry32
	entry.Size = uint32(unsafe.Sizeof(entry))
	ret, _, _ := process32First.Call(snapshot, uintptr(unsafe.Pointer(&entry)))
	for ret != 0 {
		pid := entry.ProcessID
		if pid != 0 && pid != self {
			handle, _, _ := openProcess.Call(processQueryLimitedInformation, 0, uintptr(pid))
			if handle != 0 {
				buf := make([]uint16, 32768)
				size := uint32(len(buf))
				ok, _, _ := queryFullProcessImageName.Call(handle, 0, uintptr(unsafe.Pointer(&buf[0])), uintptr(unsafe.Pointer(&size)))
				closeHandle.Call(handle)
				if ok != 0 {
					image := strings.ToLower(syscall.UTF16ToString(buf[:size]))
					if image == destClean || strings.HasPrefix(image, prefix) {
						return true
					}
				}
			}
		}
		entry.Size = uint32(unsafe.Sizeof(entry))
		ret, _, _ = process32Next.Call(snapshot, uintptr(unsafe.Pointer(&entry)))
	}
	return false
}

func relaunch(dest, launch string) {
	exe := launch
	if !filepath.IsAbs(exe) {
		exe = filepath.Join(dest, launch)
	}
	if !fileExists(exe) {
		return
	}
	cmdLine, err := syscall.UTF16PtrFromString(`"` + exe + `"`)
	if err != nil {
		return
	}
	dirPtr, err := syscall.UTF16PtrFromString(dest)
	if err != nil {
		return
	}
	var startup syscall.StartupInfo
	startup.Cb = uint32(unsafe.Sizeof(startup))
	var process syscall.ProcessInformation
	_ = syscall.CreateProcess(nil, cmdLine, nil, nil, false, 0, nil, dirPtr, &startup, &process)
	if process.Thread != 0 {
		_ = syscall.CloseHandle(process.Thread)
	}
	if process.Process != 0 {
		_ = syscall.CloseHandle(process.Process)
	}
}

func fileExists(path string) bool {
	info, err := os.Stat(path)
	return err == nil && !info.IsDir()
}
