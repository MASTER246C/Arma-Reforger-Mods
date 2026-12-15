# Changelog

## Release numbering policy

- The active development line remains `1.4.x`. Fixes, balancing, test corrections, documentation changes, and incremental additions advance only the patch number: `1.4.1`, `1.4.2`, and so on.
- A new middle version such as `1.5.0` is reserved for a fully furnished update organized around one substantial feature goal. It is not used merely because another test build was made.
- `1.4.1-server-test` is the current packaged and deployed server-test identity. Player capture/use verification remains pending.

## 1.4.1-server-test — Captured-base service access

- Fixed the ownership split that left native supply caches and other static service objects affiliated with their original prefab faction after the strategic base changed hands.
- Base-owned static logistics and service composition hierarchies now follow the new US, USSR, or COE/FIA owner on every capture and recapture while preserving stored supplies and structures.
- Requested vehicles explicitly do not follow later base ownership changes.
- Added structured ownership-transfer evidence and registered native supply storage as a base economy object.
- Changed the runtime identity from `1.4.0-server-test` to `1.4.1-server-test`; build schema 2 and player-profile schema 3 are unchanged, so no migration is required.
- Added a separate feasibility design for eliminating a faction and proportionally reallocating its players between the two survivors. That saved-state feature is not implemented in this repair patch.
- Static validation, Workbench compilation/packaging, VPS hash checks, guarded deployment, startup, both UDP listeners, 12 sectors, 12 terminals, and 12 native storage registrations passed on September 4, 2026. Multiplayer ownership-transfer use remains the acceptance test.

## 1.4.0-server-test — Persistent home-FOB oil sales

- Added a server-authoritative action that sells one eligible truck barrel at the player's original faction home FOB for 10 earned credits.
- Added stable Bohemia-identity player profiles stored as JSON under the dedicated server profile, with currency, lifetime oil-delivery, lifetime oil-sale, schema, and bounded transaction-history fields.
- Added provenance tracking for free home-delivery oil across bases, trucks, hand carrying, vehicle/relay spending, and refunds so recurring safety-net oil cannot be laundered into player currency.
- Changed the runtime version from `1.3.0-server-test` to `1.4.0-server-test`, the build schema from `1` to `2`, and the player-profile schema from `2` to `3`.
- Kept employee/refinery upgrades, trading, intelligence, ammunition progression, and RP groups out of this release so the first saved-data boundary can be tested by itself.
- Local static validation and Workbench packaging passed. The build was deployed to the dedicated server on September 4, 2026 and passed startup/service verification; multiplayer oil-sale and restart-persistence verification remain pending.

## 1.3.0-server-test — Tactical readability

- Added a client-only top-center compass with a three-digit bearing and cardinal/intercardinal headings.
- Replaced bulky strategic labels with compact base, supply, oil, relay, attack, defense, and capture-progress text.
- Added a rotating compact player-position marker and one-minute base-resource marker refresh.
- Changed the human-readable runtime product from `Community Hub Frontline` to `Attack on Chevron of Everon` and the runtime version from `0.5.0-dev` to `1.3.0-server-test`.
- Kept the stable internal short key `ch_frontline`, faction key `FIA`, and save schema version `1`; no saved-data migration is required.
- Deployed the server-test package on September 4, 2026; player verification remains pending the matching Workshop/client package.

## 0.5.0-dev — Phase 5 standalone small field

- Removed the stock Conflict adapter and all `SCR_Campaign*` references from Community Hub Frontline source.
- Moved startup ownership to the purpose-built `CH_FrontlineGameMode` instead of globally modding `SCR_BaseGameMode`.
- Added standalone authored sector components with authoritative living-character presence scans.
- Enforced connected-front capture, captured-supply preservation, FIA/HQ-only replenishment, stabilization, strategic asset authorization, and total domination in the standalone runtime.
- Changed staged launch paths to Community Hub world and mission-header resources; the zero GUID is a deployment-blocking placeholder until Workbench saves the mission header.
- Preserved Phase 4 as tag `recovery/phase4-conflict-final-20260831`.

## 0.4.0-dev — Phase 4 Conflict small field

- Corrected dedicated-server readiness detection to use vanilla Conflict's authoritative `IsBasesInitDone()` flag instead of the proxy-only active-base replication counter.
- Added structured wait and failure reasons for live base-binding diagnostics.
- Confirmed the live Arland corridor binds US HQ, four FIA objectives, and USSR HQ with no Community Hub script errors.
- Added tracked Phase 4 VPS deployment definitions with empty gameplay/admin passwords, plus an unattended local packaging helper.
- Added runtime discovery of initialized stock Conflict bases on Arland.
- Bound existing BLUFOR/OPFOR HQs and four evenly spaced real bases into the six-base Frontline chain.
- Normalized the four selected objectives to FIA and seeded them to at least 500 supplies.
- Mirrored real vanilla ownership changes and current supplies into the Community Hub registry with structured logs.
- Added a 120-second safe binding timeout that leaves vanilla Conflict unchanged if required bases or factions never initialize.
- Excluded the first 30 seconds of startup FPS from all rolling/session performance samples.
- Moved design-only JSON out of the addon resource tree to remove Community Hub-owned Workbench resource warnings.

## 0.3.0-dev — Phase 2/3 source foundation

- Added a connected, reciprocal frontline graph and adjacency-gated capture progression.
- Added strategic-site identities, capture stabilization, and land/site/supply asset gates independent of player rank.
- Added atomic idempotent supply spending plus physical cargo identity/deposit contracts.
- Added FIA campaign state, finite early heavy reserves, permanent replacement cutoff, and persistent supplied insurgent capabilities.
- Added FIA defender/QRF budgets, abstract/physical cells, camps, caches, recovery eligibility, and permanent-defeat rules.
- Added current/15-minute-low-driven FIA load shedding and FIA director metrics.
- Expanded static validation for script braces, starting ownership, reciprocal graph edges, and balance-policy invariants.

## 0.1.0-dev — Phase 1 source foundation

- Added stable Core, Performance, and Frontline Enfusion projects.
- Added shared identity, progression, achievement, license, and organization contracts.
- Added rolling server FPS sampling and structured health logs.
- Added six-base vertical-slice ownership initialization.
- Added FIA/home-HQ supply production policy.
- Added server-authoritative capture progress and ownership transactions.
- Added ten-minute total-domination hold state.
- Added versioned JSON schemas and tomorrow's Workbench/live-test checklist.
