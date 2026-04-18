# Architecture

This document describes the component layout, boundaries, and data flow of `vpn-apple-kit`. It is the reference document we use internally when integrating this client into a commercial VPN or privacy product.

## Components

```
┌──────────────────────────────────────────────────────────────────────┐
│                           Host Application                           │
│  (SwiftUI / UIKit / AppKit — connect button, region picker, account) │
└───────────────┬──────────────────────────────────────┬───────────────┘
                │                                      │
     App Group shared container             Observer / EventChannel
     (encrypted config + status.json)               (Swift)
                │                                      │
┌───────────────▼──────────────────────────────────────▼───────────────┐
│                         WireGuardKit Wrapper                         │
│     ── TunnelManager ── ProfileStore ── TelemetryBridge ──           │
└───────────────┬──────────────────────────────────────────────────────┘
                │
                │ NETunnelProviderManager / NEVPNManager (sys API)
                ▼
┌──────────────────────────────────────────────────────────────────────┐
│                    Packet Tunnel Provider Extension                  │
│               (runs in its own process, ~50MB memory cap)            │
│  ── WireGuardKit (Go userspace via bridged Swift) ──                 │
│  ── LogRingBuffer ── HandshakeObserver ── EndpointRotator ──         │
└──────────────────────────────────────────────────────────────────────┘
                │
                │ UDP (WireGuard transport)
                ▼
┌──────────────────────────────────────────────────────────────────────┐
│                Access Node (proxy-platform, Go)                      │
│                                                                      │
│  ── WireGuard server peer ── profile issuance ── telemetry           │
└──────────────────────────────────────────────────────────────────────┘
```

## Process & trust boundaries

| Boundary                             | Mechanism                                                  | Why                                              |
|--------------------------------------|------------------------------------------------------------|--------------------------------------------------|
| Host App ↔ Packet Tunnel Extension   | NETunnelProvider IPC + App Group shared container          | Extensions run in a separate sandboxed process   |
| Extension ↔ Keychain                 | `kSecAttrAccessGroup` with shared keychain group           | Allow extension to read private key on launch    |
| Extension ↔ Access Node              | WireGuard UDP with ephemeral session keys                  | Zero trust — server never sees long-term keys    |
| Host App ↔ Backend (issuance)        | HTTPS + short-lived activation token                       | One-shot binding, revocable server-side          |
| Host App ↔ Telemetry Sink            | HTTPS + signed device id                                   | Observability without PII leakage                |

## Data flow: first-time activation

1. **User pastes activation link** (or opens a `wgkit://activate?token=…` deep link)
2. **Host app** calls `POST /api/v1/profile/consume { token, device_id }` on the backend
3. **Backend** validates the token (single-use, short TTL, SHA-256 hash lookup) and if `device_id` is new, allocates a slot (max 3 per order) and returns a WireGuard profile
4. **Host app** writes profile to App Group container and calls `TunnelManager.applyProfile(_:)`
5. **Tunnel Manager** installs an `NETunnelProviderManager` configuration and calls `startVPNTunnel()`
6. **Packet Tunnel Extension** launches, reads the profile from the App Group, starts WireGuardKit with the ephemeral session keys
7. First handshake succeeds → extension writes `status.json` to the container → host app observes a `.connected` state

## Data flow: reconnect on subsequent launches

1. **Host app** launches — observes `NEVPNManager.connection.status`
2. If status is `.disconnected` and the user toggles Connect, the existing profile in App Group is used
3. No backend round-trip is required until the profile expires or is revoked

## Connection state machine

Exposed from the tunnel to the host app:

```
disconnected ──▶ connecting ──▶ connected ──▶ reconnecting ──▶ connected
      ▲              │                │              │
      │              ▼                ▼              ▼
      └────────── failed ◀── failed ◀── failed ◀── failed
```

`failed` carries a typed error enum (`ReasonCode`) — `.handshakeTimeout`, `.endpointUnreachable`, `.profileExpired`, `.revokedByServer`, `.systemDenied`, etc. The host app maps these to user-facing messages and retry policies.

## Memory budget

The Packet Tunnel Extension runs under Apple's ~50 MB memory cap. Our budget:

| Component              | Budget   | Notes                                         |
|------------------------|----------|-----------------------------------------------|
| WireGuardKit (Go)      | ~18 MB   | Static overhead; scales mildly with peer count |
| Ring buffer + logs     | ~4 MB    | 64 KB per log line, 64 lines                  |
| Swift runtime + XPC    | ~8 MB    | Baseline                                     |
| Working set + packets  | ~10 MB   | Steady-state tunnel traffic buffers           |
| **Headroom**           | **~10 MB** | Reserved for peak traffic and OS overhead   |

## macOS-specific considerations

On macOS, the client ships as both:

1. A regular app with a packet-tunnel Network Extension (requires user approval)
2. A System Extension with NetworkExtension entitlement (requires notarization + `com.apple.developer.networking.networkextension` + `packet-tunnel-provider`)

The System Extension flavor is required for system-wide tunneling. The notarization configuration and Hardened Runtime settings are in `Developer.xcconfig.template`.

## Security assumptions

- Long-term private keys **never leave** the device Keychain
- Activation tokens are **single-use**, **hashed server-side**, and **revocable**
- The Extension holds only session-scoped state; a crash or kill wipes all in-memory secrets
- The App Group container is **encrypted at rest** by the OS
- All traffic between the client and access-node uses WireGuard's Noise IK handshake (forward secrecy)

## What we changed from upstream

- Replaced the default config-paste UI flow with a **token-consume** entry point
- Added an **observable state machine** via Combine publisher
- Wired **structured telemetry** into the Extension (upstream logs only to a flat buffer)
- Added a **macOS System Extension target** with notarization profile template
- Added **profile hot-swap** — switch endpoints without tearing down the tunnel when possible

## References

- [WireGuard Protocol Paper](https://www.wireguard.com/papers/wireguard.pdf)
- [Apple Network Extension Programming Guide](https://developer.apple.com/documentation/networkextension)
- Sibling project: [`proxy-platform`](https://github.com/tunacosgun/proxy-platform) — the server-side half of this architecture.
