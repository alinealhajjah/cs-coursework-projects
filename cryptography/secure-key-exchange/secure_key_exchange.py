from Crypto.Cipher import AES
from Crypto.Random import get_random_bytes
import hashlib, base64

p, g = 23, 5

def pub(x):
    return pow(g, x, p)

def secret(x, y):
    return pow(y, x, p)

def key(s):
    return hashlib.sha256(str(s).encode()).digest()

def encrypt(msg, k):
    c = AES.new(k, AES.MODE_EAX)
    data, tag = c.encrypt_and_digest(msg.encode())
    return [base64.b64encode(x).decode() for x in (data, c.nonce, tag)]

def decrypt(data, nonce, tag, k):
    c = AES.new(k, AES.MODE_EAX, base64.b64decode(nonce))
    return c.decrypt_and_verify(base64.b64decode(data), base64.b64decode(tag)).decode()

a, b = 7, 4

A = pub(a)
B = pub(b)

s1 = secret(a, B)
s2 = secret(b, A)

print("Alice Public Key:", A)
print("Bob Public Key:", B)
print("Shared Secret:", s1)

if s1 == s2:
    print("Key Exchange Successful")

k = key(s1)

msg = input("Message: ")

encrypted = encrypt(msg, k)

print("\nEncrypted:", encrypted[0])

print("Decrypted:", decrypt(encrypted[0], encrypted[1], encrypted[2], k))