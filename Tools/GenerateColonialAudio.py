"""Generate colonial music with the Gemini Lyria API. Never prints the API key."""
import base64
import json
import os
import sys
import urllib.error
import urllib.request

KEY_PATH = os.path.join(os.environ.get("TEMP", "."), "htl-audio", "key.txt")
OUT_DIR = os.path.join(os.path.dirname(os.path.dirname(os.path.abspath(__file__))), "Content", "HoldTheLine", "Audio")
LOG_PATH = os.path.join(os.environ.get("TEMP", "."), "htl-audio", "generate-log.txt")

PROMPTS = {
    "MenuMusic": (
        "Instrumental only. No vocals, no lyrics, no singing. "
        "A 30-second colonial American fife and drum march from the 1770s, "
        "steady marching tempo, wooden field drum and fife, loopable menu theme."
    ),
    "Drum": (
        "Instrumental only. No vocals, no melody, no fife, no trumpet. "
        "Solo 18th century military field drum cadence, snare and bass drum, "
        "steady march tempo, loopable."
    ),
    "Trumpet": (
        "Instrumental only. No vocals, no drums, no singing. "
        "Solo natural trumpet and bugle calls from an 18th century army, "
        "short military signals, brass only."
    ),
    "Victory": (
        "Instrumental only. No vocals, no lyrics. "
        "A triumphant 18th century fife, field drum, and natural trumpet fanfare "
        "for a battlefield victory. No modern instruments."
    ),
    "Defeat": (
        "Instrumental only. No vocals, no lyrics. "
        "A somber 18th century field drum and low natural horn piece for a lost battle. "
        "Slow, sparse, no singing."
    ),
}


def log(message):
    os.makedirs(os.path.dirname(LOG_PATH), exist_ok=True)
    with open(LOG_PATH, "a", encoding="utf-8") as handle:
        handle.write(message + "\n")
    print(message)


def load_key():
    env_key = os.environ.get("GEMINI_API_KEY") or os.environ.get("GOOGLE_API_KEY") or ""
    if env_key.strip():
        return env_key.strip()
    if not os.path.isfile(KEY_PATH):
        log("NO_KEY_FILE")
        return ""
    with open(KEY_PATH, "r", encoding="ascii") as handle:
        return handle.read().strip()


def extract_audio(payload):
    candidates = payload.get("candidates") or []
    for candidate in candidates:
        content = candidate.get("content") or {}
        for part in content.get("parts") or []:
            inline = part.get("inlineData") or part.get("inline_data")
            if inline and inline.get("data"):
                return base64.b64decode(inline["data"]), inline.get("mimeType") or inline.get("mime_type") or ""
    return b"", ""


def generate(name, prompt, key):
    url = "https://generativelanguage.googleapis.com/v1beta/models/lyria-3-clip-preview:generateContent"
    body = {
        "contents": [{"parts": [{"text": prompt}]}],
        "generationConfig": {"responseModalities": ["AUDIO", "TEXT"]},
    }
    request = urllib.request.Request(
        url,
        data=json.dumps(body).encode("utf-8"),
        headers={"Content-Type": "application/json", "x-goog-api-key": key},
        method="POST",
    )
    try:
        with urllib.request.urlopen(request, timeout=180) as response:
            raw = response.read()
            status = response.status
    except urllib.error.HTTPError as exc:
        detail = exc.read().decode("utf-8", errors="replace")
        detail = detail.replace(key, "[redacted]") if key else detail
        log(f"FAIL {name} http={exc.code} {detail[:400]}")
        return False
    except Exception as exc:
        log(f"FAIL {name} error={type(exc).__name__}")
        return False

    try:
        payload = json.loads(raw.decode("utf-8"))
    except json.JSONDecodeError:
        log(f"FAIL {name} status={status} not-json bytes={len(raw)}")
        return False

    audio, mime = extract_audio(payload)
    if not audio:
        text_bits = []
        for candidate in payload.get("candidates") or []:
            for part in (candidate.get("content") or {}).get("parts") or []:
                if part.get("text"):
                    text_bits.append(part["text"][:180])
        log(f"FAIL {name} status={status} no-audio mime={mime} text={' | '.join(text_bits)[:300]}")
        return False

    ext = ".wav" if "wav" in mime.lower() else ".mp3"
    path = os.path.join(OUT_DIR, name + ext)
    with open(path, "wb") as handle:
        handle.write(audio)
    log(f"OK {name} bytes={len(audio)} mime={mime} file={name}{ext}")
    return True


def main():
    key = load_key()
    if not key:
        return 1
    os.makedirs(OUT_DIR, exist_ok=True)
    if os.path.isfile(LOG_PATH):
        os.remove(LOG_PATH)
    names = sys.argv[1:] or list(PROMPTS.keys())
    failed = 0
    for name in names:
        prompt = PROMPTS.get(name)
        if not prompt:
            log(f"FAIL {name} unknown")
            failed += 1
            continue
        if not generate(name, prompt, key):
            failed += 1
    log(f"DONE failed={failed}")
    return 0 if failed == 0 else 2


if __name__ == "__main__":
    raise SystemExit(main())
