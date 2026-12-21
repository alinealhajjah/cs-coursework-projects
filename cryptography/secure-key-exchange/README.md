# Secure Key Exchange Using Diffie-Hellman and AES

A Python program that simulates how two people, Alice and Bob, can agree on a secret encryption key over an insecure network **without ever sending the key itself**, then use that key to encrypt and decrypt a message with AES.

*Course project for CSCI361, Lebanese International University.*
*Team: Aline Alhajjah and Rama Oweis.*

## Objectives

- Simulate a secure key exchange.
- Generate a shared secret key.
- Encrypt a message using AES.
- Decrypt the message successfully.

## How Diffie-Hellman Works

Diffie-Hellman is a method that allows two people to create the same secret key over an insecure network without sending the secret key itself.

1. Alice and Bob publicly agree on two numbers: a prime number **p** and a base (generator) **g**.
2. Each of them chooses a **private key** that they never share: Alice picks **a**, Bob picks **b**.
3. Each one calculates a **public key** and sends it to the other:
   - Alice: `A = g^a mod p`
   - Bob: `B = g^b mod p`
4. Each one combines the other person's public key with their own private key:
   - Alice: `K = B^a mod p`
   - Bob: `K = A^b mod p`
5. They both get the same value **K**, which becomes their **shared secret**.

An attacker who listens to the whole conversation sees `p`, `g`, `A` and `B`, but cannot work out the private keys or the shared secret.

### From shared secret to encrypted message

Diffie-Hellman doesn't encrypt anything by itself: it only creates the shared secret. The program then:

1. Hashes the shared secret with **SHA-256** to get a 32-byte **AES-256 key**.
2. Encrypts the message with **AES in EAX mode**, which provides both encryption and authentication (a tag that detects if the message was modified).
3. Decrypts the message with the same key and verifies the tag.

```
Alice                                    Bob
private a                                private b
A = g^a mod p   ──────── A ────────▶
                ◀─────── B ────────      B = g^b mod p
K = B^a mod p                            K = A^b mod p
        └──────── same shared secret K ────────┘
                         │
              SHA-256(K) → AES-256 key
                         │
          AES-EAX encrypt  ⇄  decrypt + verify
```

## Code Walkthrough

The full program is in [`secure_key_exchange.py`](secure_key_exchange.py).

| Part | What it does |
|---|---|
| `p, g = 23, 5` | The public prime number and generator, known to both Alice and Bob |
| `pub(x)` | Calculates `g^x mod p`: turns a private key into a public key |
| `secret(x, y)` | Calculates `y^x mod p`: combines your private key `x` with the other person's public key `y` |
| `key(s)` | Converts the shared secret to a string, then bytes, and hashes it with SHA-256 to get a 32-byte AES-256 key |
| `encrypt(msg, k)` | Creates an AES cipher in EAX mode, encrypts the message, generates an authentication tag, and returns the ciphertext, nonce and tag as Base64 text |
| `decrypt(data, nonce, tag, k)` | Recreates the AES cipher with the same key and nonce, decrypts the ciphertext, and verifies the message was not modified |
| `a, b = 7, 4` | Alice's and Bob's private keys |
| Main program | Computes both public keys and shared secrets, checks they match, builds the AES key, then encrypts and decrypts the user's message |

## How to Run

Requires Python 3.

```bash
pip install -r requirements.txt
python secure_key_exchange.py
```

Type a message when asked.

## Sample Output

```
Alice Public Key: 17
Bob Public Key: 4
Shared Secret: 8
Key Exchange Successful
Message: Hello Bob, this is Alice!

Encrypted: 2NDpbIoN5au7UFrB944rUAFzZ/sdLrDPjg==
Decrypted: Hello Bob, this is Alice!
```

The ciphertext changes every run, because AES-EAX uses a new random nonce each time, but the message always decrypts correctly.

## Advantages and Limitations

**Advantages**
- It works even if someone is listening to all communication.
- Attackers cannot determine the private keys from the public values.

**Limitations**
- Basic Diffie-Hellman does not verify identities. Without authentication, an attacker can perform a **man-in-the-middle attack** by establishing separate keys with each party.

## Security Notes

This program is a **learning simulation**, so it uses small, fixed values to make the math easy to follow. A real-world implementation would be different:

| In this project | In real-world systems |
|---|---|
| `p = 23`, so there are only 22 possible shared secrets and an attacker could try them all instantly | Primes of 2048 bits or more, or elliptic-curve Diffie-Hellman (e.g. X25519) |
| Private keys are fixed (`7` and `4`) | Private keys are generated randomly for every session |
| SHA-256 of the shared secret is used as the key | A key derivation function such as HKDF |
| No authentication | Public keys are authenticated with digital signatures and certificates, as in TLS 1.3 |

## Project Reflection

Although we learned about many encryption types in this course, we found Diffie-Hellman key exchange the most interesting, because it doesn't encrypt the message. Instead, it creates a shared secret that can later be used as an encryption key. We also learned how AES uses that shared secret to encrypt and decrypt data securely, and most importantly how Diffie-Hellman and AES complement each other: first they establish a shared secret over an insecure network, and then they use that secret to encrypt the actual data.

We developed our Python programming skills, because we had to implement the key exchange and integrate it with AES encryption. Although we faced difficulties using Python libraries and understanding the mathematics, in the end it all worked together as planned.

## Project Files

- [`secure_key_exchange.py`](secure_key_exchange.py): the program
- [`requirements.txt`](requirements.txt): the Python library needed (PyCryptodome)
- [`docs/diffie-hellman-report.docx`](docs/diffie-hellman-report.docx): the project report
- [`docs/presentation.pptx`](docs/presentation.pptx): the presentation slides
