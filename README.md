# vpn-apple-kit

> Production-ready WireGuard VPN client for Apple platforms — iOS, iPadOS, macOS — with a reference Network Extension, Keychain-backed configuration vault, and an integration surface designed for commercial subscription VPN products.

<p align="left">
  <img alt="Platforms" src="https://img.shields.io/badge/Platforms-iOS%20%7C%20iPadOS%20%7C%20macOS-blue?style=flat-square">
  <img alt="Swift" src="https://img.shields.io/badge/Swift-5.9%2B-F05138?style=flat-square&logo=swift&logoColor=white">
  <img alt="License" src="https://img.shields.io/badge/License-MIT-green?style=flat-square">
  <img alt="Maintained" src="https://img.shields.io/badge/Maintained%20by-Tunasoft%20Yazılım-181717?style=flat-square">
</p>

---

## What this is

`vpn-apple-kit` is Tunasoft Yazılım's production-grade fork and integration layer over the WireGuard protocol for Apple platforms. It contains:

- A **reference `NEPacketTunnelProvider`** implementation that we have hardened and extended for commercial VPN and access-broker products
- **WireGuardKit** bindings and a Keychain-backed configuration vault compatible with App Groups
- A **macOS System Extension** packaging with notarization and Hardened Runtime configuration
- Integration hooks for **activation-token workflows** (one-shot device binding, server-issued profiles, ephemeral keys)
- Telemetry bridge from native Swift to host applications (handshake success, throughput, last-endpoint)

See [`ARCHITECTURE.md`](./ARCHITECTURE.md) for the component diagram and data flow, and [`ROADMAP.md`](./ROADMAP.md) for planned work.

## Why this fork exists

We ship commercial subscription VPN and proxy-access products and needed a stable Apple-side foundation that:

1. Supports **server-issued profiles** — the client never asks the user to paste a config; the backend issues a device-bound profile and the client consumes it.
2. Keeps the **advanced protocol console** out of the user UI (our clients mandate this for non-technical end-users).
3. Integrates cleanly with our [`proxy-platform`](https://github.com/tunacosgun/proxy-platform) access-node backend — which runs WireGuard + VLESS + XRay — without requiring users to understand either.
4. Emits **structured telemetry** that we can feed into operational dashboards (latency, handshake failure ratio, endpoint health).

The upstream WireGuard project is excellent, but its UX assumes power users who paste configs. This fork is tuned for products whose user surface is "connect / disconnect / choose region."

## Features

- ✅ **NEPacketTunnelProvider** — single packet-tunnel provider that can switch between WireGuard profiles on the fly
- ✅ **App Group shared configuration** — main app and extension share encrypted profile state
- ✅ **Keychain integration** — private keys, pre-shared keys, and session tokens stored in Keychain with correct accessibility flags
- ✅ **Network Extension entitlement template** — preconfigured `.entitlements` files for the Xcode targets
- ✅ **Connection state machine** — explicit `disconnected | connecting | connected | reconnecting | failed` states emitted through an `EventChannel`-style observer
- ✅ **macOS System Extension** — tunnels system-wide with correct notarization profile
- ✅ **iPadOS support** — the same `NEPacketTunnelProvider` binary runs on iPad without additional effort
- ✅ **Structured logging** — native log ring buffer tailable from a host application over XPC

## Platforms

| Platform  | Minimum Version | Tunnel API                                         |
|-----------|-----------------|----------------------------------------------------|
| iOS       | 15.0            | `NEPacketTunnelProvider`                           |
| iPadOS    | 15.0            | `NEPacketTunnelProvider`                           |
| macOS     | 12.0            | `NEPacketTunnelProvider` + System Extension         |

## Getting started

### 1. Clone

```bash
git clone https://github.com/tunacosgun/vpn-apple-kit.git
cd vpn-apple-kit
```

### 2. Configure team ID

```bash
cp Sources/WireGuardApp/Config/Developer.xcconfig.template Sources/WireGuardApp/Config/Developer.xcconfig
# Edit to set DEVELOPMENT_TEAM and APP_GROUP_ID
```

### 3. Install tooling

```bash
brew install swiftlint go
```

### 4. Open in Xcode

```bash
open WireGuard.xcodeproj
```

### 5. Select target and build

Pick `WireGuardiOS` or `WireGuardmacOS` from the scheme selector and build (`⌘B`) or run (`⌘R`) on a real device. Simulator does not support Network Extension; a real device or Mac is required.

## Integration with a subscription product

If you are integrating this into a commercial VPN or privacy product with a Go backend:

1. Your backend issues a **per-device profile** containing server public key, endpoint, allowed IPs, and a short-lived activation token.
2. The client app consumes the activation link (deep link or clipboard) and calls a `profile/consume` endpoint that returns the WireGuard config blob.
3. `WireGuardTunnelManager.applyProfile(_:)` writes the config to the Network Extension and starts the tunnel.
4. Telemetry events (`handshakeSucceeded`, `endpointRotated`, `tunnelFailed`) stream back over the App Group bridge and can be forwarded to your backend on a schedule.

See [`docs/INTEGRATION.md`](./docs/INTEGRATION.md) for a step-by-step integration guide covering activation tokens, App Group setup, entitlement configuration, and telemetry plumbing.

## Related Tunasoft projects

- [`proxy-platform`](https://github.com/tunacosgun/proxy-platform) — Go-based universal access node that runs WireGuard + VLESS + XRay and issues profiles consumed by this client.
- [`identity-hub`](https://github.com/tunacosgun/identity-hub) — authentication server that issues the short-lived activation tokens.
- [`flutter-toolkit`](https://github.com/tunacosgun/flutter-toolkit) — Flutter plugin collection for wrapping Network Extension state inside a cross-platform mobile shell.

## Credits

Built on top of the WireGuard® open-source protocol and reference implementation. Original Apple client work is licensed under MIT. This fork is maintained by Tunahan Coşgun and Duygu Durmuş at Tunasoft Yazılım and extended for commercial subscription-VPN use cases.

## License

MIT — see [`COPYING`](./COPYING).

## Contact

- 📧 [info@tunahancosgun.dev](mailto:info@tunahancosgun.dev)
- 🌐 [tunahancosgun.dev](https://tunahancosgun.dev)
- 📅 [Book a consultation](https://cal.com/tunacosgun/intro)
