# Roadmap

Planned and in-progress work on `vpn-apple-kit`. Maintained by Tunasoft Yazılım. Priorities reflect the needs of commercial subscription-VPN and access-broker products we deliver.

## Near term

### 🚧 Profile hot-swap on macOS System Extension
Switching regions currently tears the tunnel down and re-establishes. For macOS System Extension builds we want a soft hand-off so long-lived TCP connections survive region switches. Dependency: needs a coordinated peer-rotate flow on the access-node side (tracked in `proxy-platform#wg-hotswap`).

### 🚧 Always-on wake-up semantics
iOS 17 changed how always-on tunnels behave after device wake. We have a fix branch that extends the inactivity timer for VoIP-background apps; needs validation on iPad before merge.

### 🚧 XPC-based log tailing
Replace the current App-Group `status.json` polling with an XPC listener so host apps can subscribe to telemetry in real time. Reduces CPU when the UI is open to a status dashboard.

## Next

### ⏳ Mixed-protocol provider (WireGuard + VLESS)
Single `NEPacketTunnelProvider` that can run either WireGuard or a VLESS/XRay userspace stack, selected by the server-issued profile. This is the integration point with our [`proxy-platform`](https://github.com/tunacosgun/proxy-platform) multi-protocol access nodes.

- [ ] Design doc for packet-tunnel dispatch layer
- [ ] XRay core ported to Swift-callable binary under memory budget
- [ ] Feature flag for test rollout
- [ ] Memory budget report CI check

### ⏳ iOS System Extension-like packaging investigation
macOS has System Extensions; iOS does not. Investigate whether Apple's iOS 17 `.appex` bundle constraints allow a similar "tunnel everything" UX without requiring user approval on each launch. Likely blocked on Apple policy; parked for quarterly review.

### ⏳ Device attestation hooks
Add a pluggable `DeviceAttestor` protocol so host apps can inject DeviceCheck / App Attest tokens into the activation-consume request, and servers can enforce genuine-device policies for high-trust customers.

## Later

### 📦 Swift Package Manager-first distribution
Move the core `TunnelManager` + `ProfileStore` modules out of the monolithic Xcode project into a standalone Swift Package so they can be consumed by third-party host apps without cloning the whole repo.

### 📦 Split host app UX reference out of core
The bundled SwiftUI UX is a reference for our integrations, not a product. Plan to extract it into a `vpn-apple-kit-example` repo and keep this one library-focused.

### 📦 iOS 18 Network Extension improvements
Track incoming iOS 18 Network Extension API changes (especially around `NETunnelProvider` lifecycle). Early-adopt where they reduce state-sync complexity.

## Accepted, not scheduled

- Wireshark-compatible pcap dump from tunnel (developer-only flag)
- IPv6-only endpoint support
- Traffic obfuscation layer for regions with DPI-based WireGuard blocking
- Migration guide from the upstream WireGuard Apple reference client

## Non-goals

To keep the scope honest about what this repo is **not** trying to do:

- ❌ A general-purpose WireGuard power-user client (upstream covers that well)
- ❌ A config editor or QR code scanner UI for manually pasting configs
- ❌ Cross-platform (Android / Linux / Windows) — other repos in our portfolio cover those
- ❌ A userspace VPN that works without the Network Extension entitlement

## Release cadence

We cut a release tag when a meaningful integration feature lands. See [Releases](https://github.com/tunacosgun/vpn-apple-kit/releases) for history.

## Contributing to the roadmap

If you are using this kit for a product and need something on the roadmap accelerated (or an item added), open an issue describing your use case or email [info@tunahancosgun.dev](mailto:info@tunahancosgun.dev). Commercial engagements can be prioritized.
