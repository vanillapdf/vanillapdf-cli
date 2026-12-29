# sign

Manage digital signatures in a PDF.

---

## add

Apply a digital signature using a PKCS#12 certificate.

### Synopsis

```
vanillapdf-cli sign add <input> -o <output> -k <key-file> [-p <password>] [--digest <alg>]
    [--name <name>] [--reason <reason>] [--location <location>] [--no-signing-time]
```

### Arguments

| Argument | Required | Description |
|---|---|---|
| `input` | Yes | Source PDF file |
| `-o`, `--output` | Yes | Signed output file |
| `-k`, `--key` | Yes | PKCS#12 key file (`.p12` or `.pfx`) |
| `-p`, `--password` | No | Key file password |
| `--digest` | No | Message digest algorithm (default `sha256`; Ed25519 keys require `sha512`) |
| `--name` | No | Signer name recorded in the signature |
| `--reason` | No | Reason for signing |
| `--location` | No | Location of signing |
| `--no-signing-time` | No | Do not record a signing time (set to the current time by default) |

The `--name`, `--reason`, and `--location` values are read back by
[`sign list`](#list). The signing time (`/M`) is set to the current time unless
`--no-signing-time` is passed.

The signature is added to the end of the file and the rest stays the same, so a
document can be signed several times and the earlier signatures stay valid. Signing
fails if it would break an existing signature: when the structure of the file is
damaged, or when the document is certified so that no changes are permitted.

RSA, ECDSA and Ed25519 keys are supported. Ed25519 signatures always use
SHA-512 (RFC 8419), so pass `--digest sha512` with an Ed25519 key. Ed448 keys
are not supported for signing.

### Examples

```sh
vanillapdf-cli sign add contract.pdf -o contract-signed.pdf \
    -k my-certificate.p12 -p "passphrase" \
    --name "Jane Smith" --reason "Approved" --location "London, UK"
```

Sign with an Ed25519 key:

```sh
vanillapdf-cli sign add contract.pdf -o contract-signed.pdf \
    -k ed25519-certificate.p12 -p "passphrase" --digest sha512
```

---

## list

List all digital signatures embedded in a PDF.

### Synopsis

```
vanillapdf-cli sign list <input> [--json] [--password <password>]
```

### Arguments

| Argument | Required | Description |
|---|---|---|
| `input` | Yes | PDF file to inspect |
| `--json` | No | Emit results as JSON |
| `--password` | No | Password for an encrypted input |

### Example

```sh
vanillapdf-cli sign list contract-signed.pdf
```

```
File: contract-signed.pdf
Signature #1:
    Name: Jane Smith
    Reason: Approved
    Location: London, UK
    Contact: jane@example.com
    Signing Time: 2026-05-14T09:30:00+01:00
Signatures: 1
```

For each signature the Name, Reason, Location, Contact, and Signing Time (`/M`,
formatted as ISO 8601) are shown; fields not present are omitted. Control characters
are shown as `\x` and two digits. A signature
that cannot be read is reported as an error entry and does not abort the listing.

### JSON output

```sh
vanillapdf-cli sign list contract-signed.pdf --json
```

```json
{
  "file": "contract-signed.pdf",
  "signatures": [
    {
      "index": 1,
      "name": "Jane Smith",
      "reason": "Approved",
      "location": "London, UK",
      "contact": "jane@example.com",
      "signing_time": "2026-05-14T09:30:00+01:00",
      "error": null
    }
  ]
}
```

Absent fields are `null`, so every signature object has the same keys. If a
signature could not be read, `error` holds the reason and the other fields are
`null`.

---

## verify

Verify the digital signatures in a PDF using system or custom trusted certificates.

### Synopsis

```
vanillapdf-cli sign verify <input> [options]
```

### Arguments

| Argument | Required | Description |
|---|---|---|
| `input` | Yes | Signed PDF file to verify |
| `-c`, `--trusted-cert` | No | PEM certificate file to add to the trust store (repeatable) |
| `--no-system-certs` | No | Do not load system default trusted certificates |
| `--skip-cert-validation` | No | Skip certificate chain validation (cryptographic check only) |
| `--check-signing-time` | No | Verify certificate validity at the time of signing |
| `--allow-weak` | No | Allow weak digest algorithms (MD5, SHA-1, RSA < 2048) |
| `--json` | No | Output results as JSON |
| `--password` | No | Password for an encrypted input |

### Example

```sh
vanillapdf-cli sign verify contract-signed.pdf
```

```
File: contract-signed.pdf
Signature #1:
  Status: Valid
  Signature valid: yes
  Document intact: yes
  Covers whole document: yes
  Certificate trusted: yes
  Signer: Jane Smith
```

With a custom trust store and JSON output:

```sh
vanillapdf-cli sign verify contract-signed.pdf \
    --no-system-certs -c my-ca.pem --json
```

```json
{
  "file": "contract-signed.pdf",
  "changed_after_signing": false,
  "signatures": [
    {
      "index": 1,
      "status": "CertificateUntrusted",
      "message": "Certificate validation failed: self-signed certificate",
      "signature_valid": true,
      "document_intact": true,
      "coverage": "whole_document",
      "covers_whole_document": true,
      "certificate_trusted": false,
      "signer": "Jane Smith"
    }
  ]
}
```

`message` and `signer` are `null` when they are not known.

### Status

| `status` | Meaning |
|---|---|
| `Valid` | The signature matches the document and the certificate is accepted |
| `Invalid` | The signature does not match: the document was changed after signing, or another key was used |
| `CertificateExpired`, `CertificateNotYetValid`, `CertificateUntrusted` | The signature matches, but the certificate is not accepted |
| `WeakAlgorithm` | The algorithm is too weak, see `--allow-weak` |
| `MalformedSignature` | The signature is damaged, for example its byte range does not fit the file |
| `UnsupportedSignatureFormat` | The type of signature is not supported, such as document timestamps |
| `MissingCertificate` | The signature does not contain the certificate of the signer |
| `Unknown` | The signature could not be checked for another reason |

`signature_valid` and `document_intact` are also `false` when the signature could not be
checked. Only `Invalid` means that something does not match.

### Changes after signing

A signature covers the file as it was when it was signed. Content can be added
after that without breaking the signature: `Document intact` is still `yes`, but
`Covers whole document` is `no`.

This is normal for a document signed by several people, as each signature covers
only the ones before it. If no valid signature covers the whole document, a warning
is printed to `stderr`, and `changed_after_signing` is `true` in the JSON output.
Check such a document before relying on its signatures, as what it shows may have
changed. The warning does not affect the exit code.

### Signatures that leave out content

A signature always leaves out its own bytes. If it leaves out anything else, that part
could have any content without breaking the signature. A warning is printed to `stderr`,
and `coverage` is `partial` in the JSON output. Do not rely on such a signature. It is not
checked for changes after signing, and does not affect the exit code.

### Coverage in the JSON output

| `coverage` | `covers_whole_document` | Meaning |
|---|---|---|
| `whole_document` | `true` | Everything but the signature itself |
| `earlier_revision` | `false` | The file as it was when it was signed, content was added later |
| `partial` | `false` | Other parts are left out as well |
| `null` | `null` | Not known, as the signature is damaged or not supported |

### Exit code

| Code | Meaning |
|---|---|
| `0` | The status of every signature is `Valid`, or there are no signatures |
| `1` | A signature has another status, including `CertificateUntrusted`, or the file could not be read |
