# Architecture

DZ LIVE STUDIO is a native Windows 10/11 x64 app: C++20 core, Qt 6.12.1
QML UI (Arabic RTL / English / French), libobs (obs-studio 33.0.3) loaded
dynamically at runtime, SQLite for local state, CMake build.

## Module diagram

```mermaid
flowchart TB
    subgraph UI["ui/ - Qt QML"]
        Shell[App shell / navigation]
        Studio[Studio: scenes, preview, mixer]
        Output[Output paths + preflight]
        Settings[Settings]
    end
    subgraph App["app/ - application layer"]
        VM[View models / controllers]
        SelfTest[--self-test entry]
    end
    subgraph Core["core/ - platform-independent C++20"]
        Engine[Engine abstraction]
        Scenes[Scenes and sources model]
        Audio[Audio model]
        Paths[Output path model A/B/C/D]
        Events[Event provider interface]
        Store[SQLite store]
    end
    subgraph Runtime["Runtime-loaded"]
        LibObs[obs.dll - libobs 33.0.3]
        Plugins[OBS plugins + data]
    end
    subgraph Services["services/"]
        Broker[Auth Broker - self-hosted]
    end
    Shell --> VM
    Studio --> VM
    Output --> VM
    Settings --> VM
    VM --> Engine
    VM --> Scenes
    VM --> Audio
    VM --> Paths
    VM --> Events
    VM --> Store
    Engine -. dynamic load .-> LibObs
    LibObs --> Plugins
    VM -. QR login HTTPS .-> Broker
```

If `obs.dll` is absent, the engine abstraction reports an
engine-unavailable state and the UI shows it honestly; the app does not
crash and does not pretend to stream (ADR-0002).

## Data flow: going live

```mermaid
flowchart LR
    Cam[Camera / screen / media] --> Src[Sources]
    Mic[Microphone] --> Mix[Audio mixer]
    Src --> Scene[Active scene]
    Scene --> Enc[libobs encode]
    Mix --> Enc
    Enc --> Rec[Local recording]
    Enc --> P{Output path}
    P -->|A native partner| A[Unavailable: awaiting TikTok approval]
    P -->|B virtual cam/audio| B[TikTok LIVE Studio - not guaranteed]
    P -->|C manual RTMP| C[User-supplied server/key]
    P -->|D record only| Rec
```

## Data flow: QR login

```mermaid
sequenceDiagram
    participant App as DZ LIVE STUDIO
    participant Broker as Auth Broker (self-hosted)
    participant TikTok as TikTok Login Kit
    App->>Broker: Start QR login session
    Broker->>TikTok: Authorization request (client key)
    TikTok-->>App: QR code shown to user
    Note over App,TikTok: User scans with TikTok app
    TikTok-->>Broker: Callback with authorization code
    Broker->>TikTok: Exchange code (client_secret stays on broker)
    Broker-->>App: Session result for the app
```

The `client_secret` exists only in the broker environment — never in the
app, the ZIP, logs, or the repository (ADR-0004).

## Data flow: events

```mermaid
flowchart LR
    Test[TEST event generator - labeled] --> Bus[Event bus]
    Community[Community provider - disabled by default] -. opt-in .-> Bus
    Official[Official provider - unavailable until TikTok grants access] -. future .-> Bus
    Bus --> UI2[Alerts / overlays / statistics]
```

No provider may present simulated data as real (ADR-0005).

## Build and delivery flow

```mermaid
flowchart LR
    Zip[DZ-LIVE-STUDIO.zip uploaded as-is] --> Actions[GitHub Actions windows-2022]
    Actions --> Deps[build.ps1 -Stage deps: Qt + obs-studio pinned]
    Deps --> Build[build.ps1 -Stage build: cmake, ctest, self-test]
    Build --> Pkg[Portable ZIP + optional installer]
    Pkg --> Release[Artifacts / Releases]
```
