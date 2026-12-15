# Community Hub Frontline: player guide

## The situation

Oil has been discovered on Everon. The United States and Soviet Union have landed on different coasts to take the island and its oil from the local government. FIA controls the inland towns, Highway Control, Chotain Oil Refinery, and Airport Command.

The server supports 128 players: 58 US, 58 USSR, and 12 FIA. During this test, each faction uses one large shared group. A later RP organization menu will let players create or join permanent squads, mercenary groups, PMCs, traditional units, and milsim groups.

## First five minutes

1. Pick US, USSR, or FIA in faction selection and deploy at that faction's starting base.
2. Open the map or hold **J** for the objective list. Color-coded task markers show every strategic objective and its current owner. The blue `YOU` marker follows and rotates with your character. Compact base labels show `S` supplies, `O` oil, and `R+`/`R-` relay state. US and USSR see a faction-only `ATK` marker. If one of their bases comes under capture, a separate orange `DEF` marker shows capture percentage without hiding the attack order. COE sees both armies' current advance targets.
3. Find the vanilla supply-storage yard and the nearby request tent at the starting base. The yard holds the supplies; the tent spends those stored supplies to build an arsenal, helipad, repair workshop, and oil storage.
4. Follow your faction route below. Clear enemy players and AI from the capture circle, then hold it for 333 seconds. This test build permits one attacker so a solo tester can capture. The planned live rule is two attackers, except when total server population is three or fewer.
5. Defend captured ground. A captured FIA sector immediately stops replenishing supplies, although the supplies already there remain.

## Faction objectives

### US — 58 players

Start at Lamentin Coastal HQ. Advance through Le Moule, Morton West, and Highway Control. After Highway Control, push to Chotain Oil Refinery, Montignac Highway, and FIA Airport Command. Entre-Deux and Provins are optional eastern objectives after Highway Control.

### USSR — 58 players

Start at Saint-Pierre Coastal HQ. Advance through Saint-Pierre North, Morton East, and Highway Control. After Highway Control, push to Chotain Oil Refinery, Montignac Highway, and FIA Airport Command. Entre-Deux and Provins are optional eastern objectives after Highway Control.

### FIA — 12 players plus AI

Stop Russia and America. Intel says they favor highways. Defend the route towns, Highway Control, Chotain, Montignac, and Airport Command. Use cheap mines and IEDs, ambushes, refillable FIA supplies, and AI defenders to create chaos and delay both armies. FIA is not a third conventional army and cannot win total domination.

## Supplies and oil

- Supplies pay for base facilities, infantry equipment, fortifications, civilian vehicles, unarmed transport, and supply trucks.
- Oil pays for armed vehicles, APCs, tanks, artillery, and helicopters.
- FIA starts with 32 barrels at Airport Command. The reserve is sized for the planned two-heavy-item mix. In this dependency-free test, two FIA BTR-70 APCs cost 20 oil and leave 12 barrels; tanks remain disabled until a clean licensed asset passes validation.
- Every 60 minutes, an owned home base receives up to 32 barrels: President MASTER246C sends the US delivery, Mother Russia sends the USSR delivery, and the government oil workers deliver FIA's oil.
- Chotain Oil Refinery also produces one barrel per minute for its owner.
- Park an M923 or faction Ural supply truck within 15 metres of the request tent. Use **Load 1 Oil Barrel** or **Unload 1 Oil Barrel** to move one barrel per action. The truck carries 16; every loaded barrel is visible in its bed.
- Oil can be loaded at an owned, stabilized producer or a base with oil storage. Unloading requires oil storage at the destination. Barrels in a destroyed truck are lost.
- US and USSR HQs generate 500 supplies per minute. FIA sites generate supplies only while FIA owns them; Airport Command generates 450 per minute and other FIA objectives generate 75–200 per minute.

## Winning

US or USSR must capture every strategic objective, including the opposing home HQ, and hold total domination without an active capture for ten minutes. FIA can be eliminated and exists to disrupt both advances.

## New to Arma Reforger?

Use the vanilla tutorial from **Main Menu > Play > Tutorial**. The vanilla Field Manual is available from **Main Menu > Field Manual** or **Pause Menu > Field Manual** and covers movement, equipment, map use, radios, vehicles, and other base game systems.

Official references:

- https://community.bistudio.com/wiki/Arma_Reforger:Getting_Started
- https://community.bistudio.com/wiki/Arma_Reforger:Field_Manual
## Vanilla supply storage and vehicles

Every objective has a default vanilla supply-storage yard. Its native Reforger supply container is the authoritative balance; the request tent has no supply inventory of its own. Tent construction and vehicle requests check and spend the nearby yard's real balance.

- **Request Light Transport** costs 75 supplies and spawns an empty faction vehicle.
- **Request Supply Truck** costs 125 supplies and spawns an empty faction truck.
- Move the requested vehicle off its marked spawn area before requesting another one.
Use the vanilla storage yard's normal logistics interactions to load and unload native supply-capable vehicles. Use **Check Base Supply Storage, Oil and Relay** at the request tent to read the same vanilla storage balance.

## Radio relay network

Seven approved sites can build a relay: Lamentin HQ, Saint-Pierre HQ, Morton Highway Control, Chotain Oil Refinery, Montignac Highway, FIA Airport Command, and Provins East. A relay costs 300 supplies and its first hour costs one oil. It automatically draws one more oil every 60 minutes. If the base cannot pay, the relay goes offline; add oil and use **Restart / Prepay Radio Relay**. Capturing a relay base disables the old network until the new owner refuels it.

When all seven sites are online, their overlapping 7.5 km coverage reaches more than 99% of the operational test area. Each approved objective marker says `R+` when its relay is online or `R-` when it is not online. Use the request-tent status action for the detailed relay state.

## Tactical compass

The slim top-center compass follows the active camera and shows a three-digit bearing plus cardinal/intercardinal direction. It hides while the map or another menu is open. It is built into Frontline and does not add another Workshop dependency.

Dedicated supply trucks use their native supply container when available and carry the most. Utility trucks and vans carry less, light vehicles carry a small load, and armor or aircraft carry only emergency quantities. Cargo left in a destroyed vehicle is lost.

# Vehicle requests at a repair workshop

The stock-looking vehicle-maintenance menu belongs to Conflict and is not the
vehicle catalog for this standalone mode. A Community Hub repair workshop
provides three direct actions instead:

- **Request faction light vehicle** — 75 supplies.
- **Request faction supply truck** — 125 supplies; it spawns empty and may be
  loaded from the nearby supply cache.
- **Request faction APC** — 10 oil. The US receives an LAV-25, while USSR and
  FIA receive their faction BTR-70.

An APC request requires an oil storage at the same owned, stabilized base. US
and USSR must also control two forward objectives and own either a factory or an
armor yard. FIA may request its APC from any FIA-owned stabilized base with oil
storage. Each faction may have at most two active armored vehicles; losing or
deleting one frees its slot.

Tanks are not exposed in this build. Reforger 1.8 has no stock tank, and the
tested Workshop tank pair failed the clean-log and monetization-license checks.
The server-side tank request hook remains staged for a clean licensed asset.

Move the previous vehicle clear of the marked request area before ordering the
next one. A blocked pad rejects the request before supplies are charged.
