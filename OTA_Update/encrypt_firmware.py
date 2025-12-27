import os
import json
import hashlib
from Crypto.Cipher import AES

# ===== CONFIG =====
IN_FILE  = "firmware_v1.1.bin"
OUT_FILE = "firmware_v1.1.enc"
META_FILE = "firmware_v1.1.json"

# يجب أن تطابق مفتاح ESP32 تمامًا (32 bytes = AES-256)
# نفس الفكرة الموجودة في بحثك (Application-level crypto + integrity)
AES_KEY = bytes([
    0x30,0x31,0x32,0x33,0x34,0x35,0x36,0x37,
    0x38,0x39,0x41,0x42,0x43,0x44,0x45,0x46,
    0x30,0x31,0x32,0x33,0x34,0x35,0x36,0x37,
    0x38,0x39,0x41,0x42,0x43,0x44,0x45,0x46
])

def sha256_hex(data: bytes) -> str:
    return hashlib.sha256(data).hexdigest()

def main():
    with open(IN_FILE, "rb") as f:
        plain = f.read()

    plain_hash = sha256_hex(plain)

    # CTR يحتاج nonce/IV 
    nonce = os.urandom(8)
    cipher = AES.new(AES_KEY, AES.MODE_CTR, nonce=nonce)
    enc = cipher.encrypt(plain)

    # صيغة الملف: [16 bytes nonce] + [ciphertext]
    out_blob = nonce + enc
    with open(OUT_FILE, "wb") as f:
        f.write(out_blob)

    meta = {
        "version": "1.1",
        "file": OUT_FILE,
        "sha256": plain_hash,       # hash للـ plaintext (بعد فك التشفير لازم يطابق)
        "size": len(out_blob),      # حجم الملف المشفّر
        "plain_size": len(plain)    # حجم الـ bin الأصلي
    }
    with open(META_FILE, "w", encoding="utf-8") as f:
        json.dump(meta, f, indent=2)

    print("Encryption done.")
    print("SHA-256:", plain_hash)
    print("Wrote:", OUT_FILE)
    print("Wrote:", META_FILE)

if __name__ == "__main__":
    main()
