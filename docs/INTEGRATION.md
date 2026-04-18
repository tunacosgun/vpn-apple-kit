# Integration Guide

Step-by-step guide for integrating `vpn-apple-kit` into a commercial subscription-VPN or privacy product. This is the document we hand to teams embedding the kit into their host application.

## Prerequisites

- Xcode 15 or later
- Apple Developer account with **NetworkExtension entitlement** approved for your bundle ID
- A backend that can issue WireGuard profiles (or use our [`proxy-platform`](https://github.com/tunacosgun/proxy-platform))
- An **App Group** identifier shared between the host app and the Packet Tunnel Extension

## 1. Xcode project setup

### 1.1 Bundle identifiers

| Target                      | Example Bundle ID                               |
|-----------------------------|-------------------------------------------------|
| Host App (iOS/macOS)        | `dev.tunahancosgun.vpnclient`                   |
| Packet Tunnel Extension     | `dev.tunahancosgun.vpnclient.tunnel`            |
| macOS System Extension      | `dev.tunahancosgun.vpnclient.systemextension`   |

### 1.2 App Group

Create an App Group in the Apple Developer Portal named like `group.dev.tunahancosgun.vpnclient`. Enable it on every target above.

### 1.3 Entitlements

Every target needs `com.apple.developer.networking.networkextension` with the `packet-tunnel-provider` value. The host app needs the `com.apple.developer.networking.vpn.api` `allow-vpn` value.

### 1.4 Keychain sharing

Enable Keychain Sharing on the host app and extension with the same access group (e.g., `$(TeamIdentifierPrefix)dev.tunahancosgun.vpnclient`).

## 2. Profile issuance protocol

The backend must implement (or use our spec-compliant [`proxy-platform`](https://github.com/tunacosgun/proxy-platform)):

### `POST /api/v1/profile/consume`

**Request:**
```json
{
  "activation_token": "act_TXdFVWhwSnVGMGVtNnFtMWtpOVFaV2JXTzNYaw",
  "device_id": "DEVC-9A7F-41B2-E8C6",
  "platform": "ios",
  "app_version": "1.4.2"
}
```

**Success response:**
```json
{
  "profile_id": "prof_01HZ2A…",
  "config": "[Interface]\nPrivateKey = …\nAddress = 10.42.0.7/32\nDNS = 1.1.1.1\n\n[Peer]\nPublicKey = …\nEndpoint = 198.51.100.7:51820\nAllowedIPs = 0.0.0.0/0, ::/0\nPersistentKeepalive = 25",
  "expires_at": "2026-05-18T12:00:00Z",
  "slot": 1,
  "slots_used": 1,
  "slots_total": 3
}
```

**Error responses:**
| HTTP | Reason code                 | Client handling                                   |
|------|-----------------------------|---------------------------------------------------|
| 409  | `slot_exhausted`            | Show "device limit reached, contact support"      |
| 410  | `token_consumed_elsewhere`  | Show "activation link already used"               |
| 410  | `token_expired`             | Trigger `resend` flow                             |
| 403  | `device_mismatch`           | Deny — unexpected device id                       |
| 429  | `rate_limited`              | Exponential backoff up to 60s                     |

## 3. Host app code

### 3.1 Observe deep link / pasteboard

```swift
@main
struct VPNClientApp: App {
    @StateObject private var tunnelManager = TunnelManager.shared

    var body: some Scene {
        WindowGroup {
            RootView()
                .environmentObject(tunnelManager)
                .onOpenURL { url in
                    guard url.scheme == "wgkit",
                          url.host == "activate",
                          let token = URLComponents(url: url, resolvingAgainstBaseURL: false)?
                              .queryItems?.first(where: { $0.name == "token" })?.value
                    else { return }
                    Task { await tunnelManager.consumeActivationToken(token) }
                }
        }
    }
}
```

### 3.2 TunnelManager API

```swift
public actor TunnelManager {
    public static let shared = TunnelManager()

    public enum State: Equatable {
        case disconnected
        case connecting
        case connected(region: String)
        case reconnecting
        case failed(reason: ReasonCode)
    }

    public enum ReasonCode: String, Codable {
        case handshakeTimeout, endpointUnreachable,
             profileExpired, revokedByServer, systemDenied
    }

    public var state: AsyncStream<State> { /* … */ }

    public func consumeActivationToken(_ token: String) async throws { /* … */ }
    public func connect() async throws
    public func disconnect() async
    public func currentProfile() -> Profile?
}
```

### 3.3 SwiftUI observer

```swift
struct ConnectionStatusView: View {
    @EnvironmentObject var tunnel: TunnelManager
    @State private var state: TunnelManager.State = .disconnected

    var body: some View {
        VStack {
            Text(stateLabel)
            Button(buttonLabel) {
                Task {
                    switch state {
                    case .disconnected, .failed: try? await tunnel.connect()
                    case .connected:              await tunnel.disconnect()
                    default: break
                    }
                }
            }
        }
        .task {
            for await s in await tunnel.state { state = s }
        }
    }

    // … stateLabel / buttonLabel computed properties
}
```

## 4. Packet Tunnel Extension code

Most of this is pre-wired — you only adjust `Info.plist`:

```xml
<key>NEProviderClasses</key>
<dict>
  <key>com.apple.networkextension.packet-tunnel</key>
  <string>$(PRODUCT_MODULE_NAME).PacketTunnelProvider</string>
</dict>
```

`PacketTunnelProvider` reads its profile from the App Group container and starts WireGuardKit. You typically do not need to modify it unless you are adding per-app routing, a split tunnel, or a custom DNS resolver.

## 5. Testing

- Network Extension does **not** run on the simulator — use a real device
- To test profile expiration, set `expires_at` to 30 s in the future server-side and observe `.profileExpired` firing
- To test slot exhaustion, bind the same activation token on three simulators/devices, then try a fourth
- Full end-to-end walkthrough: [`docs/TESTING.md`](./TESTING.md) *(coming soon)*

## 6. Common pitfalls

| Symptom                                      | Likely cause                                     |
|----------------------------------------------|--------------------------------------------------|
| `configurationInvalid` on first launch       | App Group not enabled on extension target        |
| Tunnel connects then drops after 30s          | `PersistentKeepalive` missing on server peer     |
| Keychain access fails in extension           | Keychain Access Group mismatch                   |
| macOS System Extension not loaded            | Notarization not applied or approval pending     |
| `vpn.api permission denied`                   | `com.apple.developer.networking.vpn.api` entitlement missing |

## 7. Going live

Before shipping to the App Store / Mac App Store:

- [ ] Apple NetworkExtension entitlement request approved (can take 1–2 weeks)
- [ ] Privacy manifest includes network-tunnel usage
- [ ] Crash reporting configured to exclude tunnel bytes from telemetry
- [ ] Memory-regression CI check passes (Packet Tunnel Extension under 50 MB)
- [ ] Review guideline compliance — privacy policy link in the in-app Settings

## Support

For commercial integrations, architectural review, or prioritizing roadmap items for your product, contact [info@tunahancosgun.dev](mailto:info@tunahancosgun.dev) or book a call at [cal.com/tunacosgun](https://cal.com/tunacosgun/intro).
