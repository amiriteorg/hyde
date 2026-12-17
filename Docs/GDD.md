# Hyde — Game Design Document

> **First setting: Redhook**
>
> A design bible for an unbounded killer-or-detective sandbox in Redhook, a compact, rain-slick harbour city with a residential college at its heart, and later on Blackwater Cove, a fog-bound island reached by ferry. Controller-first on iPad Pro (M5), Unreal Engine 5, M-rated: a living town that runs itself, a role you choose, and stories that write themselves.

| Field | Value |
| --- | --- |
| **Platform** | iPad Pro (M5), controller-first; Android, scaled-down build |
| **Engine** | Unreal Engine 5 |
| **Rating** | M / 18: graphic violence and gore by default, no sexual content |
| **For** | One player: William's sister. A personal gift. |

> *Includes new proposals, marked Suggested: a production plan (resources, AI agents and skills), other environments and the title alternatives that were considered.*

## Contents

- [Pitch](#pitch)
- [Design pillars](#design-pillars)
- [Choose your life](#choose-your-life)
- [Verbs × objects × systems](#verbs--objects--systems)
- [Inspirations](#inspirations)
- [Main setting: Redhook](#main-setting-redhook)
  - [The playable slice](#the-playable-slice)
  - [Faces of the city](#faces-of-the-city)
  - [How killer play changes](#how-killer-play-changes)
  - [How detective play changes](#how-detective-play-changes)
  - [Heat and the police in the city](#heat-and-the-police-in-the-city)
  - [Systemic hooks](#systemic-hooks)
  - [Mood and art direction](#mood-and-art-direction)
  - [Unreal Engine 5 on the M5 iPad Pro](#unreal-engine-5-on-the-m5-ipad-pro)
  - [Playable footprint (phase 1)](#playable-footprint-phase-1)
  - [Later expansion](#later-expansion)
  - [What changes with Redhook as the main setting](#what-changes-with-redhook-as-the-main-setting)
- [The island (island chapter)](#the-island-island-chapter)
- [Blackwater Academy (island chapter)](#blackwater-academy-island-chapter)
- [History and folklore (island chapter)](#history-and-folklore-island-chapter)
- [The residents (island chapter)](#the-residents-island-chapter)
  - [Who they are](#who-they-are)
  - [Routines](#routines)
  - [Secrets and sandbox edges](#secrets-and-sandbox-edges)
  - [Voices](#voices)
  - [Key relationships](#key-relationships)
- [Killer mode: the double life](#killer-mode-the-double-life)
  - [The day](#the-day)
  - [The code](#the-code)
- [Witnesses, heat and the police](#witnesses-heat-and-the-police)
- [Detective mode](#detective-mode)
- [The adaptive killer](#the-adaptive-killer)
- [Living-town systems](#living-town-systems)
- [Forensics and evidence physics](#forensics-and-evidence-physics)
- [The murder sandbox](#the-murder-sandbox)
- [Emergent stories](#emergent-stories)
- [Scenarios and story threads](#scenarios-and-story-threads)
- [Core loops](#core-loops)
- [The director and dialogue](#the-director-and-dialogue)
- [Controls and UI](#controls-and-ui)
- [Progression, saves and seeds](#progression-saves-and-seeds)
- [Art direction](#art-direction)
- [Audio direction](#audio-direction)
- [How a life ends](#how-a-life-ends)
- [Content, gore and settings](#content-gore-and-settings)
- [Personal touches](#personal-touches)
- [Engine and tech architecture (Unreal Engine 5)](#engine-and-tech-architecture-unreal-engine-5)
- [Scope plan](#scope-plan)
- [Production: resources, agents and skills](#production-resources-agents-and-skills)
  - [Resources](#resources)
  - [Proposed AI agent team](#proposed-ai-agent-team)
  - [Skills and playbooks to create](#skills-and-playbooks-to-create)
  - [Workflow and governance](#workflow-and-governance)
- [Risks](#risks)
- [New proposals (Suggested)](#new-proposals-suggested)
- [Other environments (Suggested)](#other-environments-suggested)
  - [St Wenna's Sanatorium](#st-wennas-sanatorium)
  - [Hollin Water](#hollin-water)
  - [The Marlowe Winter Quarters](#the-marlowe-winter-quarters)
  - [Lachance Parish](#lachance-parish)
  - [Cinder Flats](#cinder-flats)
  - [RMS Corvina](#rms-corvina)
- [Game name: Hyde](#game-name-hyde)
  - [Considered alternatives (Suggested)](#considered-alternatives-suggested)

## Pitch

Hyde is set in Redhook, a compact, dense slice of a rain-slick, New York-style harbour city: towers, brownstones and walk-ups, a small park, a short waterfront with piers and a ferry slip, one subway line, and a residential college at its heart. The town runs itself, and you choose who you are in it. The ferry from the waterfront leads, in a later chapter, to Blackwater Cove, the island described below.

**Blackwater Cove, the island chapter**

Blackwater Cove is a fog-bound island town 14 km off the coast, with a harbour, a crooked hotel, a church, a lighthouse on a tidal rock, an old tin mine, dark woods and, on the hill above it all, Blackwater Academy: an elite residential college where 300 students live, study and watch each other.

The town runs itself. Students go to class, fall out, fall in love, cheat and gossip; the fishermen go out before dawn; the constable does his rounds. You choose who you are in it. Live a double life as a student or a teacher with a knife in your locker and a list in your head, or be the detective hunting a killer who lives on the island, watches you back and adapts. There is no script to finish. There is a town, and what you do to it.

| Property | Value |
| --- | --- |
| **Title** | Hyde |
| **Main setting** | Redhook, a compact slice of a New York-style city. Blackwater Cove is a secondary island location, reached by ferry as a later chapter. |
| **Genre** | Open-world systemic crime sandbox: social stealth, murder, investigation |
| **Feel** | Dexter's double life, Yandere Simulator's school, Hitman's sandboxes, GTA's freedom |
| **Lead platform** | iPad Pro (M5), played with a controller |
| **Secondary** | Android, scaled-down build |
| **Engine** | Unreal Engine 5 |
| **Camera** | Close third-person, controller-driven |
| **Rating** | M / 18: graphic violence and gore by default, disturbing themes, no sexual content |
| **Length** | Endless. A life lasts until you're caught, you die, you stop, or you leave on the ferry. |
| **Audience** | One player: William's sister. A personal gift. |

## Design pillars

1. **The town runs itself.** About 40 named residents and 300 students live full lives whether you act or not. Nothing waits for you.
2. **Choose a life, not a mission.** Pick a role and an identity. Set your own targets, motives, rules and goals. Stories emerge; nothing is mandatory.
3. **Yes, and.** Every reasonable idea has a systemic answer. No invisible walls, no “you can't do that”. A locked door can be picked, its key copied, its hinges burned or its owner talked round.
4. **People are people.** Residents see, remember, misremember, scream, run, report, gossip, lie, blackmail and hold grudges. A witness is a person with a life, not a trigger volume.
5. **Everything leaves a trace.** Blood, prints, fibres, footprints, tool marks, CCTV, receipts, gossip, missed classes. One evidence engine powers both roles.
6. **The law is a system.** From a tired constable to a mainland task force with a lab, interviews, lineups and one sergeant who has decided it's you.
7. **Unflinching.** Violence has weight: real wounds, real blood, bodies that must go somewhere, and consequences that hurt for months of game time.
8. **Systems over scripts.** We author rules, people and ingredients; their collisions write the content.

> **How this stays buildable.** One dense slice of city, not a whole city (Blackwater Cove follows later as a small island chapter). About 40 object tags and 19 verbs produce hundreds of interactions without hand-scripting each one. Residents are data assets driven by one behaviour model. The police run the same evidence pipeline the player uses. Breadth is cut (one compact city slice, a small vehicle set, no firearms economy) to buy depth.

## Choose your life

| Role | You are | Your day | What you want |
| --- | --- | --- | --- |
| **Killer** | A resident with a double life: student, teacher, café barista, night porter, fisherman or nurse | Classes or shifts, friends, grades or wages, reputation | Whatever you decide: one target, a list, a rival ruined, a town in terror. Don't get caught. |
| **Detective** | A detective-club student, the constable's new deputy or a mainland investigator | Investigate on your own schedule; the killer keeps theirs | Identify the killer, build a case that holds, survive them noticing you |
| **Free life** | Anyone, no killer seeded | Live on the island | Chaos, pranks, heists, feuds, romance drama, or just watching the town |
| **Scenario** | A set-up story thread on top of the sandbox | Varies | See Scenarios |

Identity choice sets your home, keys, schedule, uniform, friends and what people expect of you. A student has curfew, lockers and grades; a teacher has a staff key and nobody questions them in the corridors; a fisherman has a boat and a 04:30 alibi on open water.

## Verbs × objects × systems

*Distinct systemic outcomes per pair (0–3) in the MVP content plan*

| Verb ↓  Object → | People | Doors & locks | Fire & fuel | Food & drink | Chemicals & meds | Blades & tools | Vehicles | Heights & rails | Heavy props | Documents & phones | Clothing & uniforms | Water & tide |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| **Stalk / tail** | **3** | 1 | 0 | 1 | 0 | 0 | **2** | 1 | 0 | **2** | **2** | **2** |
| **Talk / manipulate** | **3** | **2** | 0 | 1 | 1 | 0 | 1 | 0 | 0 | **2** | 1 | 0 |
| **Spread rumour** | **3** | 0 | 1 | 0 | 1 | 1 | 0 | 0 | 0 | **3** | 1 | 0 |
| **Pick up / carry** | **3** | **2** | **2** | **2** | **2** | **3** | 1 | 1 | **3** | **3** | **2** | 1 |
| **Throw** | **2** | 1 | **3** | **2** | **2** | **3** | 1 | **2** | **3** | 1 | 1 | **2** |
| **Break** | **2** | **3** | **2** | 1 | **2** | **2** | **3** | **3** | **3** | **2** | 1 | 1 |
| **Lock / unlock** | **3** | **3** | 1 | 1 | **3** | 1 | **3** | **2** | 1 | **2** | 1 | 1 |
| **Climb** | 1 | **2** | 0 | 0 | 0 | 1 | **2** | **3** | **3** | 0 | 0 | **2** |
| **Hide / hide in** | **3** | **2** | 1 | 1 | 1 | **2** | **3** | **2** | **2** | **2** | **3** | **2** |
| **Set on fire** | **3** | **2** | **3** | 1 | **2** | 1 | **3** | 1 | **2** | **3** | **3** | 0 |
| **Tamper** | **2** | **3** | **3** | **3** | **3** | **2** | **3** | **3** | **3** | **3** | **2** | **3** |
| **Dose / poison** | **3** | 0 | 1 | **3** | **3** | 0 | 0 | 0 | 0 | 0 | 1 | 1 |
| **Attack** | **3** | 1 | **2** | 1 | 1 | **3** | **2** | **3** | **3** | 1 | 1 | **3** |
| **Disguise** | **3** | **2** | 0 | 1 | 1 | 1 | 1 | 0 | 0 | **2** | **3** | 0 |
| **Drive / sail** | **2** | 1 | 1 | 0 | 0 | 0 | **3** | 1 | 1 | 0 | 0 | **3** |
| **Clean up** | **2** | **2** | **3** | 1 | **3** | **2** | **2** | 1 | 1 | **2** | **3** | **3** |
| **Dispose** | **3** | 1 | **3** | 1 | **3** | **3** | **3** | **2** | **2** | **2** | **2** | **3** |
| **Plant / frame** | **3** | **3** | **2** | **2** | **3** | **3** | **2** | 1 | **2** | **3** | **3** | 1 |
| **Photograph / record** | **3** | 1 | 1 | 1 | 1 | 1 | **2** | 1 | 1 | **3** | **2** | 1 |

*Each cell gives the number of distinct systemic outcomes for that verb and object pair, from 0 to 3, in the MVP content plan.*

A cell isn't a scripted interaction; it's a rule meeting a tag. Add the systems layer (weather, tide, time of day, witnesses, heat, reputation) and each pair branches again.

| Verb | Object | System | What can happen |
| --- | --- | --- | --- |
| **Spread rumour** | A photo Jasper took | The gossip graph | Clementine is “seen” with Hale's exam papers; she's suspended within two days and loses the council. |
| **Tamper** | Rooftop railing | Gale + Eliot's 22:00 smoke | He leans on it. The fall reads as an accident until Sami finds fresh tool marks on the bolts. |
| **Dose** | The swim squad's energy drink | Lab chemicals + Hale's records | Eliot collapses in the pool at 06:15; the lab's missing stock points at Hale. |
| **Clean up** | Blood on the dorm bathroom tiles | Bleach from Penhallow's | Looks clean; luminol shows the wipe arcs, and Arthur remembers who bought bleach at 19:40. |
| **Dispose** | A body in a tarp | Cormac's 04:30 boat + tide | Gone at sea, unless the tide brings it back to the cove on day 3. |
| **Disguise** | Caretaker's overalls | Night + fog | Students ignore you at 20 m; Tull himself knows his own overalls are missing. |
| **Set on fire** | The art block kiln room | Wind from the north-east | The whole campus evacuates: 15 minutes to search Rook's office. |
| **Sail** | The academy rowing four | Low tide over the reef | Reach the lighthouse unseen; the boat is missing from the boathouse at dawn. |

## Inspirations

| Work | What we take |
| --- | --- |
| **Dexter** | The double life, the code, a methodical killer hiding in plain sight, blood-spatter analysis, a cop who won't let it go |
| **Yandere Simulator** | A school as a murder sandbox: rivals, clubs, schedules, reputation, cleanup, disposal, social sabotage |
| **Hitman** | Social stealth, disguises, staged accidents, routines to learn, ratings |
| **GTA** | Freedom of verbs, vehicles, an escalating police response |
| **Shadows of Doubt** | A simulated town with addresses, schedules and evidence for a detective to pull apart |
| **Untitled Goose Game** | Systemic mischief: small acts that chain through people's routines |
| **Persona** | School life by day, something darker by night; calendars, clubs, bonds |
| **Danganronpa** | A closed school, murder and investigation, students as suspects |
| **Dishonored** | Chaos that reshapes the world: the more you kill, the darker the town gets |

## Main setting: Redhook

*Thousands of witnesses, and none of them looking.*

> **Setting decision.** Decided by William: Redhook is the main setting, built as one compact, dense slice of city, not a whole city. Blackwater Cove becomes a secondary island location, reached by ferry as a later chapter. Suggested: the layout, cast and numbers below are proposals for William to accept, change or cut.

Naming note: Redhook is a nod to the Red Hook waterfront in Brooklyn, and a red hook is a bloody meat hook. Earlier drafts of the name were New Calder, New Blud and Bludhaven.

Redhook is an original, fictional harbour city in the New York style, played as one compact, dense slice of roughly 6 to 10 city blocks between a small park and the river. Towers rise over brownstones and walk-ups, a short stretch of waterfront has piers and a ferry slip, one subway line runs underneath, and a college building on the park is the social hub, where students aged 18 to 21 live, study and watch each other.

The slice is dense and vertical rather than wide: rooftops, fire escapes, elevators, service stairs, basements and tunnels give each block several layers to play in. That keeps the city small enough to run well on the M5 iPad Pro while still feeling like a city. Nobody knows anybody, and you can vanish into a crowd, but every corner has a camera, every pocket has a phone, and the police have a precinct, a homicide squad and a press pack breathing down their necks.

### The playable slice

| Place | By day | By night | Sandbox value |
| --- | --- | --- | --- |
| **The towers (downtown edge)** | Office crowds in the lobby of the Ashcombe Building, food carts | Cleaners, a security desk, empty plazas | One enterable tower with elevators, service stairs and a rooftop; an unfinished tower next door with a construction site and an open concrete pour |
| **Ashgrove Heights (brownstones and walk-ups)** | Stoops, cafés, corner shops, delivery bikes | Parties, porch lights, a patrol car every hour | Shared apartments, fire escapes, roof hatches, back yards, neighbours who watch from windows |
| **Ravenhill Park (neighbourhood park)** | Joggers, dog walkers, a playground, buskers | Gates locked at dusk that nobody respects; dark paths | A small pond, a stone arch tunnel under the path, a wooded corner, night paths |
| **Corliss College building** | Lectures, clubs, the library | One dorm floor, curfew, a night porter | The social hub: rivals, lockers, a rooftop, a back stair to the park |
| **The waterfront and Cutter's Row** | Fish stalls, the ferry slip, the night shift | Bars, warehouses, an all-night diner | Two piers, cold stores, cargo, the river below; the ferry to Blackwater Cove |
| **The subway** | Packed trains at two stations: Ravenhill Park and Cutter's Row | Late trains, empty platforms, track workers | One line, a closed ghost station between the two stops, service tunnels, the third rail |

#### Key interiors

| Interior | What is inside |
| --- | --- |
| **Apartment buildings** | Two walk-ups and one tower apartment floor: the player's home, neighbours' flats, a basement laundry and the boiler room |
| **The Ashgrove Precinct** | Front desk, homicide squad room, interview rooms, holding cells and the evidence room; the city lab is off-map and results arrive the next day |
| **Sal's diner and the Night Owl bar** | The all-night diner on Cutter's Row and the bar next door: alibis, gossip and the night shift's living room |
| **The Corliss College building** | Lecture rooms, the library, the student paper's office, one dorm floor and the roof |

#### Corliss College

Corliss College is a small residential college for students aged 18 to 21. In phase 1 only its main building facing Ravenhill Park is playable: lecture rooms, the library, one dorm floor and the roof. It plays the role Blackwater Academy plays on the island: timetables, clubs, rivalries, a student paper, a gossip account everyone reads, curfew and a porter who sees who comes in late. Unlike the academy, its students can walk out into the city every night.

### Faces of the city

*Example residents to seed the city. Every character is an adult.*

| Resident | Age | Role | Hook |
| --- | --- | --- | --- |
| **Dean Evangeline Shaw** | 61 | Head of Corliss College | Protects the college's name and donors before anything else |
| **Marcus Reyes** | 20 | Student, rowing captain | Golden, careless, out by the river every dawn |
| **Priya Anand** | 19 | Student, runs the anonymous campus account | Knows every rumour first and posts most of them |
| **Theo Hart** | 21 | Student, nightclub promoter on the side | Lives in the night economy; owes the wrong people |
| **Ruth Okonkwo** | 47 | Night porter, Corliss College | Logs every late arrival; sells nothing, forgets nothing |
| **Detective Sergeant Lena Marsh** | 44 | Homicide squad, Ashgrove Precinct | Patient, unflashy, reads CCTV like other people read books |
| **Detective Frank Dolan** | 52 | Homicide squad, her partner | Instinct over procedure; decides it's you and won't let go |
| **Dr Isaac Brandt** | 58 | City medical examiner | Overworked; his backlog is a killer's best friend |
| **Gail Whitcombe** | 39 | Crime reporter, The Redhook Ledger | Turns every death into a front page and every front page into pressure |
| **Sal Moretti** | 66 | Owner, the all-night diner on Cutter's Row | Has served coffee to every cop, cabbie and killer in the neighbourhood |
| **Nadia Ferris** | 33 | Foreman, the construction tower | Knows when the concrete gets poured and who was on site |
| **Elias Grant** | 71 | Retired doorman, Ashgrove Heights | Sits on his stoop all day and remembers every face on the street |

### How killer play changes

| Change | How it works in Redhook |
| --- | --- |
| **Crowds as cover** | Rush hour at the stations, the lunch crowd by the towers or a busy night on Cutter's Row lets you walk up to anyone. Strangers don't remember strangers, so a witness in a crowd gives a vague description at best. |
| **Anonymity** | Nobody on the street knows you. A hood, a cap, a delivery jacket or a hi-vis vest makes you invisible; the danger is the people who do know you, at college and in your building. |
| **Cameras everywhere** | Shop CCTV, doorbell cameras, traffic cameras and station cameras cover most streets, and every bystander has a phone. You plan routes through blind spots, kill the power to a block, or change clothes between cameras so the trail breaks. |
| **Phone footage** | A scream draws phones, not help. A stranger's video can spread in an hour, so a public kill becomes a manhunt by morning. |
| **Transit for escapes** | Jump a train between the two stations, drop into the service tunnels, or take the ferry out. Transit cards log journeys, so paying cash, walking or using a borrowed card matters. |
| **Disposal** | The river off the piers (the current carries bodies away, or back to a pier days later), the construction site before a concrete pour, the ghost station and its service tunnels, or a cold store on the waterfront. Each route has its own risks and traces. |
| **Going up** | In a dense slice, height is space: rooftops, fire escapes, elevator shafts and service stairs are the routes nobody watches. |
| **Double life** | Lectures, a part-time job, a flatmate who notices when you come home at four with wet shoes. The city gives you room to disappear, and your own routine is still the thing that betrays you. |

### How detective play changes

| Change | How it works in Redhook |
| --- | --- |
| **A precinct and a homicide squad** | From day one there is real police in the city: patrol officers, a detective squad, a desk sergeant and a lieutenant who wants an arrest before the weekend. The player works as a college student with a detective club, a rookie detective in the squad, or a reporter. |
| **Media and press pressure** | The Redhook Ledger, TV vans and a true-crime podcast turn each death into a story. Press pressure rushes the lab, leaks evidence, and pushes the squad to arrest the wrong person. |
| **CCTV canvassing** | Pull footage door to door: shops, doorbells, stations, traffic cameras. Footage overwrites after a set time, owners refuse without a warrant, and some cameras are fake. Track a suspect camera to camera across the blocks. |
| **A larger suspect pool** | Far more possible strangers than on the island. The detective narrows the pool with transit logs, phone data, card payments and witness descriptions before any interview. |
| **Forensics lab** | A real city lab with DNA, toxicology and digital forensics, and a backlog. Priority requests cost political capital with the lieutenant; ordinary ones take days. |
| **Interviews in a city** | Witnesses move on: commuters and night-shift workers are gone by tomorrow. Some won't talk to police at all, and the night economy has its own rules. |

### Heat and the police in the city

| Heat | Trigger | Police response |
| --- | --- | --- |
| **0 · Background** | Nothing found | Normal patrols; the city ignores most things |
| **1 · Incident** | A body or a missing student | Patrol responds, the medical examiner rules, two detectives open a case |
| **2 · Investigation** | A ruled homicide or a witness report | CCTV canvass, interviews at the college, a press story |
| **3 · Task force** | A second killing or a viral video | A task force room at the precinct, extra patrols in the park and at the stations, lab priority |
| **4 · Lockdown** | A pattern, or a killing on camera | Your description on screens, stations watched, bag checks, the college locked down at night |
| **5 · Manhunt** | You're identified, or an officer is killed | Tactical teams, the piers and the ferry watched, helicopters over the park |

### Systemic hooks

- Camera coverage map: every camera has a view cone, an owner, an overwrite timer and a chance of being fake; blind spots are learnable
- Crowd density by time and place: rush hour, lunch, nightlife and empty 4 a.m. streets change who can see you
- Viral events: phone footage spreads through the city's social feed and can push Heat up faster than the police can
- Transit: trains run to a timetable, the ferry stops at dusk, journeys are logged, and delays strand people underground
- Vertical routes: rooftops, fire escapes, elevators and service stairs connect blocks above the street
- Night economy: the bar, the diner and night shifts keep the waterfront awake while the brownstones sleep
- Weather and seasons: autumn rain, fog off the river, a snowstorm that empties the streets
- Construction schedule: the unfinished tower pours concrete, locks up and changes shape over weeks
- River current: what goes in off the piers travels with the tide and turns up somewhere else on a schedule
- Press cycle: the Ledger's daily front page shapes what the city believes and what the police must be seen to do

### Mood and art direction

Rain-slick streets and wet asphalt, steam rising from street vents and manholes, sodium streetlights and the cold fluorescent light of stations, laundromats and the diner, red-brick and brownstone, old stone towers beside glass ones, autumn leaves in the park, fog rolling off the river. The look is grounded and semi-realistic, in the family of GTA V and Hitman, the same direction as the rest of the game. There is explicitly no neon and no cyberpunk look: no holograms, no glowing signage, no chrome future. Light comes from streetlamps, windows, headlights, station tubes and the lamps in the park.

| Swatch | Hex | Role |
| --- | --- | --- |
| **Wet Asphalt** | `#1B2126` | Streets, night, shadow |
| **Brownstone** | `#5A3B2E` | Houses, stoops, old brick |
| **Sodium** | `#D98E2B` | Streetlights, warm night |
| **Station Tube** | `#C9D3CF` | Fluorescent light, tiles |
| **River Grey** | `#5F6D73` | Water, fog, steel |
| **Park Rust** | `#9C4A1A` | Autumn leaves, the park |
| **Arterial** | `#9E1B1B` | Blood, danger |

### Unreal Engine 5 on the M5 iPad Pro

| Need | Approach | Notes |
| --- | --- | --- |
| **World** | One World Partition level covering the slice, with small streaming cells sized for a block; data layers for day, night, rain and festival dressing | The whole slice stays near the player, so cells stream mainly by height and interior |
| **Skyline** | HLODs for the towers in the slice, plus a non-playable HLOD backdrop of the wider city | The city reads from every rooftop without being walkable |
| **Buildings** | Modular facade kits placed as instanced static meshes (ISM and HISM) and Packed Level Actors | Brownstones and walk-ups are recombined kit pieces |
| **Interiors** | Interiors stream at doors, lobbies and elevator doors; elevators and service stairs hide loading | Only the key interiors are enterable; other buildings have shop-front interior cards |
| **Crowds** | Mass Entity crowds with LOD tiers: full characters near the player, simplified agents in the middle distance, instanced vertex-animated pedestrians beyond | Pedestrians are promoted to full residents when they witness something |
| **Traffic** | Mass traffic on lane splines with a small vehicle set; parked cars as instances | Traffic is atmosphere and cover, not a driving game |
| **Subway** | One line with two stations and the ghost station as streamed interiors; the ride between stops hides loading | Service tunnels connect to basements |
| **Lighting** | Mobile deferred renderer on Metal with baked GI per light scenario (day, dusk, night, rain), plus budgeted dynamic lights for headlights, torches and train interiors | Same rule as the main plan: no Lumen or Nanite on iPad |
| **Rain and wet streets** | A wetness parameter on shared materials, puddle and reflection decals, Niagara rain and steam vents | Planar or screen-space reflections only where they matter |
| **Simulation** | The same C++ sim core; named residents get full schedules, generated pedestrians have no memory until they see something | A compact slice keeps the sim cost close to the island's |

| Budget on the M5 | Suggested target |
| --- | --- |
| **Visible pedestrians (full and simplified)** | 150 (the main plan's crowd budget) |
| **Distant instanced pedestrians** | A few hundred as cheap vertex-animated instances |
| **Moving vehicles on screen** | About 25 |
| **Enterable buildings and key interiors** | About 10 to 12 |
| **Named residents with full schedules** | About 40, including the college |

All city budgets are targets to validate on device in the vertical slice, in line with the main plan's budgets.

### Playable footprint (phase 1)

Dense and vertical rather than wide, because of iPad performance:

- Roughly 6 to 10 city blocks in total, dense and vertical
- Two towers at the downtown edge: one enterable office tower and the unfinished construction tower
- Ashgrove Heights: brownstone rows and walk-ups around the college building
- Ravenhill Park, a neighbourhood park about a block in size
- A short waterfront stretch with two piers, the ferry slip, the diner and the bar
- One subway line with two stations and the ghost station
- Everything beyond the slice as skyline: visible from every rooftop, never walked

### Later expansion

The compact slice is phase 1; it can always be expanded later. Each of these bolts on through World Partition as new cells and data layers, without rebuilding the slice:

- The Spire District: the full downtown of towers, plazas and construction sites
- The rest of Corliss College: more buildings, the quad and the boathouse
- More subway lines and stations
- The Blackwater Cove ferry: the island chapter, reached from the ferry slip on the waterfront

### What changes with Redhook as the main setting

William chose Option B: Redhook is the main setting and Blackwater Cove is the secondary ferry-trip island chapter.

| Area | What changes |
| --- | --- |
| **Cast** | Write a new core cast of about 40 city residents and college students; the Blackwater Cove cast stays with the island chapter. |
| **Police** | Real police exist from day one, so the island's tired-constable stage does not apply in the city; press pressure becomes a major system. |
| **Art** | The biggest cost: modular city kits, the park, the waterfront, the subway, and more pedestrians and vehicles than the island needed. The compact slice keeps it manageable. |
| **Performance** | Crowds, traffic and wet streets are heavier on the M5 than fog and a small town; the vertical slice must prove frame rate early. |
| **Systems** | The core systems carry over unchanged: needs, schedules, memory, rumour, evidence, the adaptive killer and the corkboard. |
| **Blackwater Cove** | Kept as the secondary island location, reached by ferry as a later chapter, with its cast, history, scenarios and folklore as designed. |
| **Scope** | The vertical slice and MVP are now built in Redhook (see Scope plan); the island chapter moves to the full game. |

## The island (island chapter)

*Secondary setting: Blackwater Cove, the island reached by ferry from Redhook as a later chapter.*

| Place | By day | By night | Sandbox value |
| --- | --- | --- | --- |
| **Blackwater Academy** | Classes, clubs, 300 students | Dorm curfew 22:00, prefects, Tull's rounds | The main hub; see below |
| **Blackwater Light, Gull Rock** | Keeper's cottage, 117-step iron spiral | The beam sweeps the town every 12 s | Isolated on a tidal rock; a cellar tunnel to the pub |
| **The Causeway** | Wet cobbles, kelp | Floods in 40 min at the turn | Footprints last one tide; bodies go out with it |
| **The Crown Hotel** | Breakfasts, bar, 12 rooms | Silas at the desk | Working CCTV, a sealed Room 9, a service lift |
| **St Brannoc's Church** | Organ, archive, graveyard | Bell tower, open graves after funerals | Confession notebooks; a grave is a hiding place |
| **The Drowned Man** | Pub, tab ledger | Last orders 23:30 | Alibis on paper; a sea-door in the cellar |
| **Harbour & Fish Row** | Boats, chip shop, ice store | Mooring checks, foghorn | Disposal at sea, cold storage, boats |
| **Penhallow's Stores** | Food, rope, bleach, tarps, poison | Shuttered | Purchases are remembered; a board of copied keys |
| **The Square** | Market cross, notice board | Winifred's window, always lit | The island's most watched 50 metres |
| **Surgery** | Appointments, scales | Locked dispensary | Drugs; Dr Ashdown rules on deaths |
| **Ashby House** | Study, kennel, glasshouse | Dog on the lawn | The magistrate's desk: warrants |
| **Saltmarsh** | Poison garden, bees | A lantern on the causeway | Foxglove and monkshood |
| **Hangman's Wood** | Traps, Greaves' workshop | Total dark | Lime pits, lye, a place nobody goes |
| **Wheal Mercy mine** | Sealed adits | Flooded lower levels at high tide | Disposal, hidden routes, the sluice gate |
| **Generator shed** | Island power | 23:00 fuel check | Cut it and the whole island goes dark, CCTV included |

## Blackwater Academy (island chapter)

*Secondary setting: Blackwater Cove, the island reached by ferry from Redhook as a later chapter.*

A granite boarding college on the hill, founded 1893, for 300 students aged 18 to 21 in their final pre-university years, with a severe uniform, a proud tradition, and a lot it doesn't talk about. It is the densest, most watched, most social place on the island: the best place to hide in a crowd and the worst place to be seen.

| Area | Sandbox value |
| --- | --- |
| **Classrooms** | Attendance is tracked; missing class is a routine break the teachers notice |
| **Lockers** | Store weapons, disguises and evidence; students pick each other's locks; police can search them with a warrant |
| **Dormitories** | Shared rooms, curfew, prefect patrols, thin walls |
| **Rooftop** | Smokers, secrets, a rusted railing, a 22 m drop |
| **Science block** | Chemicals, Hale's lab, later Sami's field lab |
| **Pool** | 06:00 squad, slippery tiles, chlorine store |
| **Kendo dojo** | Bokken and shinai, mats, a closed room |
| **Art block and kiln** | Clay, solvents, a kiln that reaches 1,200 °C |
| **Old observatory** | Detective club; a telescope that sees the whole town |
| **Boathouse** | Rowing boats, oars, a quiet slipway |
| **Boiler room and incinerator** | Tull's 22:00 burn |
| **Infirmary** | Matron's records, sedatives, time-of-death expertise |

**School life.** Timetable, grades, clubs and friendships. Good grades and club standing raise reputation and give access (prefect keys, club rooms, staff trust).

**Rivals.** Any student can become a rival through events: a slight, a stolen place on the squad, a rumour. Rivals watch you, compete and sabotage back.

**The calendar.** Exams, swim gala, the founders' ball, a storm week, and the Lantern Festival: three days when the whole island is on campus, in masks, in the dark.

**Rules and punishment.** Detention, confiscation, suspension, expulsion. Getting someone expelled is a weapon; being expelled ends a student double life.

## History and folklore (island chapter)

*Secondary setting: Blackwater Cove, the island reached by ferry from Redhook as a later chapter.*

| Year | Event |
| --- | --- |
| **1740s** | Wreckers lure ships onto the Teeth reef with false lights. Three are hanged in what becomes Hangman's Wood. |
| **1781** | Blackwater Light is built. The first keeper is a Crane. |
| **1798** | The keeper's wife drowns on the causeway carrying a lantern: the Lady in the Water. |
| **1852** | The Ashbys open Wheal Mercy tin mine. |
| **1893** | Blackwater Academy is founded with mine money. |
| **1911** | The Mercy Disaster: 14 miners drown. The bell is rung 14 times. |
| **1963** | The mine closes, badly sealed. |
| **14 Oct 2006** | The Long Night storm: a cargo ship is lost on the reef, and 16-year-old Lily Carrow is found dead in the cove. Verdict: misadventure. |
| **2014** | An academy swimmer “gets cramp” and nearly drowns. |
| **2019** | A student, Mei Sato, vanishes on a school night. Never found. |
| **Now** | Term starts. The ferry is your only way off. |

Folklore is a live system. The Lady in the Water, the Drowned Peal of the bell and the knocking in the mine are rumours the town believes to different degrees. A high folklore meter empties the streets after dark and gets deaths blamed on the Lady; a killer can feed it, a detective can debunk it.

## The residents (island chapter)

*Secondary setting: Blackwater Cove, the island reached by ferry from Redhook as a later chapter. Every character is an adult. Around them: about 280 generated students and a dozen background islanders on the same simulation.*

### Who they are

| Resident | Age | Group | Role | Personality |
| --- | --- | --- | --- | --- |
| **Principal Augustina Rook** | 57 | Academy | Principal, Blackwater Academy | Immaculate, cold, reputation above everything. |
| **Lucian Hale** | 41 | Academy | Chemistry teacher | Charismatic, vain, the lab keys on a chain. |
| **Saoirse Quinn** | 36 | Academy | Art teacher, art club | Dreamy, intense, paints the drowned. |
| **Dominic Pryce** | 48 | Academy | PE and swim coach | Volatile, loud, ex-navy. |
| **Agatha Bell** | 63 | Academy | Matron and nurse | Kind, unflappable, counts every pill. |
| **Ambrose Tull** | 66 | Academy | Caretaker | Silent, everywhere, a ring of 140 keys. |
| **Clementine Rowe** | 19 | Academy | Student council president | Perfect, ruthless, beloved by staff. |
| **Eliot Crane** | 20 | Academy | Swim captain, the keeper's grandson | Golden, careless, everyone's crush. |
| **Haruka Sato** | 19 | Academy | Exchange student, detective club president | Precise, unblinking, reads every room. |
| **Ivy Merrow** | 19 | Academy | Student, occult society | Goth, dry, lives in the graveyard. |
| **Tobias Ashby** | 20 | Academy | Student, runs the anonymous gossip feed | Smug, curious, terminally online. |
| **Wren Ashdown** | 19 | Academy | Editor, student paper | Relentless, sleepless, camera always on. |
| **Jasper Penhallow** | 20 | Academy | Student, class clown, photographer | Loud, harmless-seeming, sees everything. |
| **Rafferty Doyle** | 20 | Academy | Student, kendo club | Hot-headed, loyal, fists first. |
| **Odette Lark** | 18 | Academy | New transfer | Quiet, polite, unknowable. |
| **Edmund Crane** | 66 | Town | Lighthouse keeper | Gruff, ritual-bound. |
| **Rev. Josiah Merrow** | 58 | Town | Vicar | Kind, overtalkative, terrified of silence. |
| **Hester Vane** | 61 | Town | Owner, the Crown Hotel | Brittle charm; every key on her belt. |
| **Silas Vane** | 38 | Town | Night porter | Soft-spoken, watchful. |
| **Dr Margaret Ashdown** | 63 | Town | Island GP and acting coroner | Brisk, unshockable. |
| **Owen Tregarthen** | 45 | Police | Island constable | Decent, overworked, avoids conflict. |
| **DI Harriet Moss** | 52 | Police | Mainland task force lead | Methodical, patient, never raises her voice. |
| **DS Ronan Blackley** | 44 | Police | Task force sergeant | Bulldog, rude, instinct over procedure. |
| **Sami Okafor** | 31 | Police | Forensic technician | Cheerful, meticulous, eats lunch at scenes. |
| **Barnaby Hollis** | 59 | Town | Harbourmaster | Big, jovial, bets on everything. |
| **Cormac Doyle** | 50 | Town | Fisherman | Silent, superstitious. |
| **Maeve Doyle** | 48 | Town | Chip shop | The island's switchboard. |
| **Thaddeus Quill** | 79 | Town | Retired mine foreman | Rambling, brilliant on bad days. |
| **Bridget Fenn** | 52 | Town | Landlady, the Drowned Man | Shrewd, motherly. |
| **Gideon Fenn** | 47 | Town | Sexton and gravedigger | Huge, gentle, nearly deaf. |
| **Wilfred Ashby** | 67 | Town | Solicitor, magistrate, council chair | Polished; threatens through courtesy. |
| **Winifred Lusk** | 86 | Town | Oldest resident | Binoculars, notebooks, razor memory for faces. |
| **Felix Marsh** | 34 | Town | True-crime podcaster | Charming, pushy, reckless. |
| **Arthur Penhallow** | 55 | Town | Shopkeeper | Penny-pinching collector. |
| **Declan Rourke** | 41 | Town | Mechanic, generator keeper | Clever mainland ex-con. |
| **Rosalind Carrow** | 54 | Town | Grieving mother | Hollowed out; her daughter's room untouched since 2006. |
| **Nathaniel Greaves** | 62 | Town | Woodsman and taxidermist | Unsettling, precise with blades and chemicals. |

### Routines

| Resident | Typical day |
| --- | --- |
| **Principal Augustina Rook** | 07:30 assembly · 09:00 office · 13:00 staff lunch · 20:00 dorm inspection · 23:00 locks the main gate |
| **Lucian Hale** | 08:30–15:30 teaching · 16:00 lab prep · 22:00 smokes on the rooftop |
| **Saoirse Quinn** | Classes · 16:00 art club · nights in the kiln room |
| **Dominic Pryce** | 06:00 pool · classes · 18:00 swim squad · 21:00 Drowned Man |
| **Agatha Bell** | 07:00 infirmary · 12:00 dorm rounds · on call all night |
| **Ambrose Tull** | 05:00 boilers · grounds all day · 22:00 incinerator burn |
| **Clementine Rowe** | 06:30 run · classes · 16:00 council · 19:00 study hall · 22:00 dorm |
| **Eliot Crane** | 06:00 pool · classes · 18:00 squad · 23:30 sneaks out to the cove |
| **Haruka Sato** | Classes · 16:00 detective club in the old observatory · night walks with a notebook |
| **Ivy Merrow** | Classes · 16:00 graveyard · 23:00 bell tower |
| **Tobias Ashby** | Sleeps late · 14:00 café · posts from the dorm all night |
| **Wren Ashdown** | Classes · 16:00 newsroom · night stakeouts |
| **Jasper Penhallow** | Classes · 16:00 photo club · 21:00 rooftop |
| **Rafferty Doyle** | 06:00 dojo · classes · 17:00 kendo · 21:00 harbour |
| **Odette Lark** | Classes · library · nobody is sure where she goes at night |
| **Edmund Crane** | 07:00 lamp off · 10:00 tobacco · 19:00 lights the lamp · 02:00 stair check |
| **Rev. Josiah Merrow** | 08:00 matins · 11:00 visits · 22:00 locks church |
| **Hester Vane** | 06:00 breakfasts · 10:00 rooms · 18:00 bar · 23:30 key round |
| **Silas Vane** | Desk 20:00–06:00 · 01:00 fire-escape smoke |
| **Dr Margaret Ashdown** | 09:00–13:00 surgery · 14:00 house calls · 20:00 sherry |
| **Owen Tregarthen** | 08:00 station · 10:00 harbour · 17:00 academy gate · 21:00 pub check |
| **DI Harriet Moss** | Arrives at Heat 3 · incident room in the church hall · briefings 08:00 and 20:00 |
| **DS Ronan Blackley** | Whatever you're doing |
| **Sami Okafor** | Scene work by day · field lab in the school science block by night |
| **Barnaby Hollis** | 05:30 harbour · 17:00 pub · 22:00 moorings |
| **Cormac Doyle** | 04:30 nets · 14:00 sleeps · 21:00 pub |
| **Maeve Doyle** | 11:00–20:00 shop · 21:00 phone round |
| **Thaddeus Quill** | 10:00 quay bench · 19:00 pub till thrown out |
| **Bridget Fenn** | 11:00 opens · 23:30 last orders · 00:30 cellar |
| **Gideon Fenn** | Graveyard by day · bell at 08:00 and 18:00 |
| **Wilfred Ashby** | 09:00 office · 13:00 Crown · 16:00 cliff walk · 21:00 whisky |
| **Winifred Lusk** | 07:00–22:00 at her window over the square |
| **Felix Marsh** | Interviews by day · 21:00–01:00 editing in the hotel bar |
| **Arthur Penhallow** | 07:00–18:00 shop · 19:00 stock-take |
| **Declan Rourke** | 07:00 generator · 23:00 fuel check |
| **Rosalind Carrow** | Garden by day · walks the causeway at every low tide |
| **Nathaniel Greaves** | Dawn traps · workshop all day |

### Secrets and sandbox edges

| Resident | Secret | Sandbox edge |
| --- | --- | --- |
| **Principal Augustina Rook** | Has buried three “accidents” to keep the academy's endowment. | Will hide a body on campus before she'll call the police. |
| **Lucian Hale** | Sells exam papers and lab chemicals to students. | Blackmail target; the lab is the island's best poison cabinet. |
| **Saoirse Quinn** | Keeps a sketchbook of every student she has watched sleeping in the dorm common room. | Perfect witness: draws what she saw, exactly. |
| **Dominic Pryce** | Held a student under in 2014. It was called cramp. | First suspect after any death near water. |
| **Agatha Bell** | Has been quietly sedating a student for Rook. | Time-of-death expert before the lab arrives. |
| **Ambrose Tull** | Has burned things for Rook he never asked about. | The incinerator is the best disposal route on the island, and he notices the smell. |
| **Clementine Rowe** | Rigged the council election; keeps dirt on everyone. | Classic rival: frame her, ruin her, or recruit her. |
| **Eliot Crane** | Is being paid by Hale to sell papers to the squad. | The most watched person on campus: hard to approach unseen. |
| **Haruka Sato** | Came to Blackwater because her sister vanished here in 2019. | The killer's natural enemy; the detective's natural ally. |
| **Ivy Merrow** | Steals from the dead: rings, letters, photos. | Out every night: a witness who can't admit where she was. |
| **Tobias Ashby** | Is “the Tide”, the anonymous account the whole island reads. | A rumour weapon: whoever controls him controls the island's story. |
| **Wren Ashdown** | Has a hidden camera in the staff room. | Her footage can hang you or clear you. |
| **Jasper Penhallow** | Copies keys from his father's board and sells them to students. | Informant for anyone who pays. |
| **Rafferty Doyle** | Put a boy in hospital last year; it was hushed up. | Easy to frame: everyone already believes it. |
| **Odette Lark** | Expelled from her last school after a fire. | Default killer identity; also the island's favourite scapegoat. |
| **Edmund Crane** | Kept the light dark for 40 minutes in the 2006 storm. | Isolated at night on a tidal rock. |
| **Rev. Josiah Merrow** | Hears confessions and writes them down. | His confession notebooks are a motive map of the island. |
| **Hester Vane** | Sealed Room 9 in 2006 after scrubbing it. | The hotel CCTV and guest ledger. |
| **Silas Vane** | The “broken” CCTV works; he keeps every tape. | Owns the island's best footage. |
| **Dr Margaret Ashdown** | Signs whatever death certificate the council needs. | Can rule a murder an accident, or reopen one. |
| **Owen Tregarthen** | Filed reports as dictated for 20 years. | First responder; easy to manage, until he isn't. |
| **DI Harriet Moss** | Her last serial case ended with the wrong man hanged in his cell. | Runs the full investigation pipeline. |
| **DS Ronan Blackley** | Suspended twice; he's right more often than he's allowed to be. | The one who decides it's you, on a hunch, and starts tailing you. |
| **Sami Okafor** | Cuts corners when Moss pushes for speed. | Lab results arrive the next morning; a tired Sami makes mistakes. |
| **Barnaby Hollis** | Wrecked a ship for the insurance in 2006; owes mainland money. | Boats, tide tables, and debts to exploit. |
| **Cormac Doyle** | Was paid to forget what he found in 2006. | His boat goes out before dawn: perfect for disposal at sea. |
| **Maeve Doyle** | Mildly blackmails half the town. | Every rumour passes through her within an hour. |
| **Thaddeus Quill** | Knows the smugglers' tunnel from the pub cellar to the lighthouse. | Map of every hidden route, if you earn it. |
| **Bridget Fenn** | Writes every tab, and every tab is an alibi. | The ledger can make or break your night. |
| **Gideon Fenn** | Notices when a grave has been disturbed. | An open grave is a hiding place; he will find it. |
| **Wilfred Ashby** | Owns half the island through the 2006 insurance money. | Signs warrants. Can be leaned on to sign, or to refuse. |
| **Winifred Lusk** | Has 40 years of notebooks on who went where. | The best witness on the island, and the most obvious one to silence. |
| **Felix Marsh** | Will publish anything, true or not. | Turns any killing into a national story and doubles police pressure. |
| **Arthur Penhallow** | A copy of nearly every key on the island. | Rope, bleach, tarps, rat poison: he remembers who bought what. |
| **Declan Rourke** | On parole for arson. | The town's default suspect. |
| **Rosalind Carrow** | Grows foxglove and monkshood. | Poison garden; a lantern on the causeway every night. |
| **Nathaniel Greaves** | Has helped someone dispose of something before. | Lime pits, lye, a butcher's workshop deep in the wood. |

### Voices

| Resident | Voice sample |
| --- | --- |
| **Principal Augustina Rook** | “This academy does not have incidents. It has misunderstandings.” |
| **Lucian Hale** | “Everything is chemistry. Including you.” |
| **Saoirse Quinn** | “Hold still. I want to remember your face.” |
| **Dominic Pryce** | “Pain is information. Listen to it.” |
| **Agatha Bell** | “Lie down, dear. Tell me where it hurts.” |
| **Ambrose Tull** | “Fire takes everything but the teeth.” |
| **Clementine Rowe** | “I don't make enemies. I make lists.” |
| **Eliot Crane** | “Relax. Nothing bad ever happens to me.” |
| **Haruka Sato** | “People lie. Footprints don't.” |
| **Ivy Merrow** | “Everyone here whispers like the walls are paying attention.” |
| **Tobias Ashby** | “If it's not posted, it didn't happen.” |
| **Wren Ashdown** | “Smile. You're on the record.” |
| **Jasper Penhallow** | “Say cheese. Or don't. I'll get you anyway.” |
| **Rafferty Doyle** | “Say that again. Slower.” |
| **Odette Lark** | “I'm just new. That's all.” |
| **Edmund Crane** | “The light's never wrong. Men are.” |
| **Rev. Josiah Merrow** | “God forgives. The island keeps a ledger.” |
| **Hester Vane** | “Every room has a number, love. Not every number has a room.” |
| **Silas Vane** | “I see everyone who comes in. Not everyone who goes out.” |
| **Dr Margaret Ashdown** | “Everyone dies of something. My job is writing down what.” |
| **Owen Tregarthen** | “Give me proof I can carry across the water, and I'll carry it.” |
| **DI Harriet Moss** | “Walk me through your evening. Slowly. Twice.” |
| **DS Ronan Blackley** | “I don't like you. I don't know why yet. I will.” |
| **Sami Okafor** | “Blood tells the truth. People just mumble.” |
| **Barnaby Hollis** | “Weather's a liar, but tide's honest.” |
| **Cormac Doyle** | “Don't whistle on the quay. You'll call her.” |
| **Maeve Doyle** | “Batter's like a secret, pet. Hides what's underneath.” |
| **Thaddeus Quill** | “Fourteen men under the hill, and the hill still breathing.” |
| **Bridget Fenn** | “I remember every pint and every lie told over it.” |
| **Gideon Fenn** | “Bell don't lie. Bell only counts.” |
| **Wilfred Ashby** | “Let's not make this unpleasant. It's such a small island.” |
| **Winifred Lusk** | “I don't gossip. I keep records.” |
| **Felix Marsh** | “Off the record? Nothing's off the record any more.” |
| **Arthur Penhallow** | “Everything's for sale. Some things just aren't on the shelf.” |
| **Declan Rourke** | “Lights go out, everyone looks at the bloke with the spanner.” |
| **Rosalind Carrow** | “The sea gave her back. The island never did.” |
| **Nathaniel Greaves** | “Everything keeps, if you treat it right.” |

### Key relationships

| From | Relationship | To |
| --- | --- | --- |
| **Hale (Chemistry)** | pays | Eliot (Swim captain) |
| **Rook (Principal)** | orders | Tull (Caretaker) |
| **Rook (Principal)** | owes | Wilfred (Magistrate) |
| **Clementine (Council)** | feeds dirt | Tobias (Gossip feed) |
| **Haruka (Detective club)** | suspects (unconfirmed) | Rook (Principal) |
| **DS Blackley (Task force)** | defies | DI Moss (Task force) |
| **Wilfred (Magistrate)** | signs warrants | DI Moss (Task force) |

## Killer mode: the double life

### The day

You still have to be someone. Attend class or work your shift, keep your grades or wages up, see your friends, show up where people expect you. Every absence is a routine break the town logs, and your reputation is the armour that makes people disbelieve what they saw.

### The code

Optionally write your own rules before you start: only the guilty, never in daylight, never a witness, always a calling card, never on campus. Keeping it grants steadier hands, a calmer mind and faster cleanup. Breaking it spikes stress and unlocks a darker inner voice that pushes for more.

| Toolkit | How it works |
| --- | --- |
| **Choose targets** | Anyone, any reason: a rival, a teacher with a secret, a witness, a stranger. Motives you pick (revenge, ambition, silence, appetite) change bonuses and how the police profile you. |
| **Stalk** | Tail at distance, learn routines, photograph schedules into your journal; get too close and they notice you. |
| **Disguise** | Uniforms, overalls, a prefect's sash, a mask at the festival. Each disguise fools certain people at certain distances. |
| **Social manipulation** | Spread rumours through the gossip graph, plant exam papers, leak photos to Tobias's feed, get someone expelled, fired or isolated before or instead of killing them. |
| **Staged accidents** | Falls, drownings, poisonings, fires, electrocution. A good one gets ruled an accident by Dr Ashdown and never reaches the task force. |
| **Direct kills** | Knives, blunt objects, strangling cord, drowning. Fast, loud, messy: blood, spatter, wounds and a struggle the forensics will read. |
| **Body disposal** | Carry (slow, conspicuous), wrap in a tarp, stash in a locker, freezer or open grave, then dispose: the incinerator, the kiln, the sea from a boat, the flooded mine, the lime pit in Hangman's Wood. Each route has its own risks and traces. |
| **Cleanup** | Mop, bleach, burn clothes, repaint, swap a stained rug. Cleaning hides blood from the eye, not from luminol. |
| **Alibis** | Be seen in two places, fake a tab at the pub, ask a friend to cover for you (they will remember you asked), set a timer on a light or a playlist. |
| **Covering** | Destroy CCTV tapes, steal the gossip feed's phone, intimidate a witness, plant evidence on someone else. |

| Meter | Rises with | Falls with | When it's high |
| --- | --- | --- | --- |
| **Stress** | Kills, near misses, breaking your code, being questioned, no sleep | Routine, friends, hobbies, sleep, keeping your code | Hand tremor, dropped items, snapping at people, mistakes in conversation |
| **Suspicion (per person)** | What they saw, heard or were told about you | Time, a good alibi, someone else getting blamed | They avoid you, report you, or try to catch you themselves |
| **Reputation (per group)** | Grades, kindness, club wins | Rumours, absences, cruelty | Low reputation makes every witness more believable |
| **Heat (island)** | Bodies, missing people, publicity | Quiet weeks, an arrest of someone else | Drives the police escalation ladder |

## Witnesses, heat and the police

| Witness reaction | Who does it | What follows |
| --- | --- | --- |
| **Scream** | Nervous, young, startled | Everyone in earshot turns; a crowd forms in 30 s |
| **Flee** | Cowards, the weak | They run to the nearest authority or friend |
| **Report** | Dutiful: prefects, staff, Owen | Police get a description and a time |
| **Confront** | Brave: Rafferty, Coach Pryce | A fight you might lose, or win and need to explain |
| **Gossip** | Social: Maeve, Tobias | Rumour spreads, distorting at every hop |
| **Blackmail** | Greedy: Jasper, Hale | Demands money, favours or a kill of their own |
| **Freeze and forget** | Shocked, drunk | Unreliable testimony that can point anywhere |
| **Film it** | Wren, any student with a phone | Hard evidence, unless the phone goes missing |

| Heat | Trigger | Police response |
| --- | --- | --- |
| **0 · Normal** | Nothing found | Owen's rounds |
| **1 · Inquiry** | A suspicious death or a missing person | Owen interviews, Dr Ashdown rules on the death |
| **2 · Watch** | A second incident or a witness report | Curfew on campus, a volunteer town watch with lanterns and dogs |
| **3 · Task force** | A ruled homicide or a national story | DI Moss, DS Blackley and Sami arrive: incident room, lab, CCTV sweeps, canvassing, lineups |
| **4 · Lockdown** | Two or more homicides | Bag searches at the academy gate, locker searches, phone seizures, ferry checks |
| **5 · Manhunt** | You're identified, or a police officer is killed | Armed response by helicopter, roadblocks on the causeway, every door knocked |

> **DS Ronan Blackley.** Blackley runs on instinct. Once his personal suspicion of you crosses a threshold, he tails you on his own time: shows up at your café shift, waits outside your dorm, goes through your bins, and tries to provoke you. You can lose him, discredit him (a rumour about his suspensions, a complaint to Moss), feed him a false lead, get him reassigned, or kill him and go straight to Heat 5.

1. **Discovery**
2. **Scene** · secure, photograph
3. **Forensics** · lab results next morning
4. **Timeline** · time of death, last seen
5. **Canvass** · interviews, CCTV, receipts
6. **Suspect list** · scored on means, motive, opportunity
7. **Warrants** · searches, surveillance
8. **Lineup or interrogation**
9. **Arrest**

Branches: Lineup or interrogation → Arrest: threshold met; Lineup or interrogation → back to Canvass: not enough.

The police AI runs this pipeline on real simulation data. Its errors are systemic too: a contaminated sample, a witness who picks the wrong face, a sergeant who ignores evidence that doesn't fit his hunch.

## Detective mode

Go anywhere, ask anyone anything. Open questions about any person, place, object or time get answers built from what that resident actually knows, believes or wants you to believe.

| Tool | How it works |
| --- | --- |
| **Scene work** | Photograph, bag and tag. Scenes persist exactly as left: blood, disturbed furniture, a window open, unless someone cleans or rain gets in. |
| **Forensics kit** | UV torch, print powder, luminol, swabs, casting plaster, tweezers for fibres, a ruler for tool marks. |
| **Blood-spatter analysis** | Read stains on a scene: drops, cast-off arcs, arterial spurts, transfer smears, voids where someone stood. Strings and angles reconstruct the attacker's position, handedness, height and number of blows. |
| **Time of death** | Body temperature, rigor, lividity, a stopped watch, stomach contents, tide marks on clothing. |
| **Lab analysis** | Send samples to Sami's field lab: blood type and DNA match, poison screen, fibre source, footwear match. Results arrive next morning; rushing them risks errors. |
| **Warrants** | Ask the magistrate (Wilfred) for a search, phone records or surveillance. He wants a reason, and he has his own reasons to say no. |
| **Surveillance** | Tail someone, run a stakeout from the observatory, plant a camera, pull CCTV from the Crown, the harbour and the academy halls. |
| **Traps** | Leak a fake lead, mark an item and see who takes it, stage a second “witness” and watch who comes for them. |
| **Informants** | Jasper sells photos, Maeve sells rumours, Winifred trades her notebooks for company, Haruka trades for help finding her sister. |
| **Interrogation** | Pressure against composure. Present evidence, bluff, empathise, use silence, play good cop with Owen. Every resident has tells under stress, and pressure can break the innocent into false confessions too. |
| **The corkboard** | Pin people, places, times, objects and statements. Contradictions pulse red. Link three facts of one chain correctly and the thread turns gold. |

## The adaptive killer

In detective mode the killer is a simulated resident from the cast or the generated students, with a public routine, a hidden routine, a method preference, a code of their own and an appetite. They live through the same systems you do.

| They notice | They may |
| --- | --- |
| **You asking about them** | Get friendlier with you, or start watching you |
| **A witness talking** | Intimidate, bribe or kill the witness |
| **Evidence being collected** | Destroy what's left: burn the clothes, break into the lab, steal tapes |
| **Pressure on a suspect** | Feed it: plant evidence on that suspect to close the case |
| **You getting close** | Lie low, switch methods, leave the island, or come for you |
| **A quiet week** | Kill again, escalating |

Fairness guard: every killing the AI commits runs through the evidence engine, so traces exist. A generator check guarantees at least three independent chains (means, motive, opportunity) stay discoverable at any moment, and that no single missable item can lock the case. Two difficulty dials: cunning (how well they clean and adapt) and appetite (how often they kill).

## Living-town systems

| System | What it is | Example |
| --- | --- | --- |
| **Needs** | Hunger, sleep, social, comfort, fear, safety, ambition | After the second body, fear beats social: the pub empties and students sleep in groups. |
| **Schedules** | Weekly templates plus daily deviations | Eliot always smokes on the roof at 22:00. Steal his cigarettes and he goes to the boathouse instead. |
| **Relationships** | Trust, affection, fear, rivalry, debt, known secrets | Hale owns Eliot through money; push Hale and Eliot gets nervous. |
| **Memory** | Episodes with who, where, when, what they wore, confidence | Winifred is 0.9 on faces and 0.4 on days. |
| **Perception** | Sight cones, light, fog, noise, attention, distance | In fog at 25 m a caretaker's overalls read as Tull. |
| **Rumour** | Facts travel the social graph with distortion per hop | “Odette was near the pool” becomes “Odette was at the pool, wet” by dinner. |
| **Fear** | Per person and per place | Nobody uses the rooftop after a death there, so it's private again. |
| **Reputation** | Per person and per group | A beloved student's alibi is believed; a loner's isn't. |
| **Grudges** | Long-lived memory of harm | Humiliate Rafferty and he'll tell the police whatever hurts you most. |
| **Crime-scene state** | Every stain, object and door persists until changed | A body in a stairwell cupboard is found on Thursday by the smell, not by a script. |

Perception and witnessing: when an event happens, every resident who could perceive it gets a memory with a confidence based on light, distance, attention and their own traits. Memories fade, merge with similar ones and bend to rumour. Leading questions can implant details. Two honest witnesses can contradict each other, and the corkboard shows it.

## Forensics and evidence physics

| Trace | Made by | Found by | Decay |
| --- | --- | --- | --- |
| **Blood and spatter** | Wounds, struggles, carrying a body | Eye, UV, luminol | Visible until cleaned; luminol finds it for weeks; rain washes outdoor stains in hours |
| **Fingerprints** | Bare hands on smooth surfaces | Powder, lab match | Persist until wiped; gloves leave fabric marks instead |
| **Footprints** | Mud, sand, blood, dust | Eye, casting | Rain 1–3 h outdoors; tide one cycle; indoors until cleaned |
| **Fibres and hair** | Contact, carrying, disguises | Tweezers, lab | Persist |
| **Tool marks** | Tampering, forcing locks | Close inspection | Persist |
| **Wounds** | Weapon, angle, force | Body examination | Tell weapon type, handedness, height |
| **Time-of-death markers** | The body itself | Temperature, rigor, lividity | Window narrows with skill and speed |
| **Residue** | Poison, bleach, accelerant, chlorine | Lab, smell, dogs | Until washed or burned |
| **Dropped items** | Struggles, running, climbing | Anyone | NPCs may pocket them and lie |
| **CCTV** | Crown, harbour, academy halls | Footage review | Tapes overwrite after 72 h unless pulled |
| **Phone and feed** | Messages, photos, posts | Warrant, theft | Deleted isn't gone until the phone is |
| **Receipts and ledgers** | Buying bleach, rope, a tab at the pub | Shopkeepers, ledgers | Persist |
| **Routine break** | Anyone out of place, including you | The sim logs it | Permanent |
| **Sighting and sound** | Being seen or heard | Testimony | Fades and distorts |

## The murder sandbox

| Tag | Examples | Interacts with |
| --- | --- | --- |
| **Sharp** | Kitchen knives, kendo-club tanto, filleting knife, scalpel, broken glass | Wounds, spatter, cuts on your hands |
| **Blunt / heavy** | Bokken, fire extinguisher, lobster pot, trophy, chandelier | Fractures, cast-off spatter, falls |
| **Flammable** | Lamp oil, solvents, petrol, hay, net tar | Fire spread by wind; accelerant residue |
| **Slippery** | Oil, pool tiles, kelp, wet paint | Falls on stairs, poolside, causeway |
| **Poisonous** | Lab chemicals, foxglove, monkshood, rat poison, sedatives | Food, drink, meds; dose and delay |
| **Weakened** | Railings, ladder rungs, jetty planks, rope | Load and wind; tool marks |
| **Electrical** | Generator, pool pump, stage lights | Water, wet floors |
| **Container** | Lockers, freezers, trunks, open graves, boats | Hiding bodies and evidence; smell over days |
| **Tidal** | Causeway, cove, mine | The tide clock erases and returns things |
| **Loud** | Bell, foghorn, generator, festival music | Masks or creates sound events |

| Method | Where | Set-up | What the investigation finds |
| --- | --- | --- | --- |
| **Rooftop railing** | Academy | Loosen two bolts before a gale | Fresh tool marks, a borrowed spanner, bolts in your locker |
| **Pool electrocution** | Academy pool | Drop the pump cable at 06:00 | Burnt fuse, a dry footprint on wet tiles |
| **Lab poison** | Science block | Swap a reagent into a drink | Missing stock, Hale's ledger, a poison screen |
| **Kiln** | Art block | Disposal, or a locked-in fire | Bone fragments in the ash, a kiln log at the wrong hour |
| **Kendo “accident”** | Dojo | A real blade swapped for a shinai at practice | Witnesses, a swapped bag, the armourer's tag |
| **Festival crowd** | Lantern Festival | A knife in the masked crowd | Spatter on a mask, CCTV from the stage, someone who saw your shoes |
| **Stairwell stabbing** | Dorm stairs | Wait between rounds | Arterial spatter, a blood trail, a prefect's timeline |
| **Oil on the stair** | Lighthouse | Oil the 114th step before the 02:00 check | Oily rag, oil on your soles |
| **Tide trap** | Causeway | A forged note sends the victim across late | Handwriting, Winifred's binoculars, a wet hem |
| **Mine sluice** | Wheal Mercy | Open the gate while the victim is below | Rust on gloves, the wheel turned |
| **Bad air** | A cottage in a blackout | Re-route generator exhaust | Vent tape, the fuel log |
| **Ice store** | Harbour | Lock them in | Tampered latch, a padlock from the shop |
| **Last orders** | Drowned Man | Monkshood in a pint | The tab ledger shows who bought the round |
| **Boat bung** | Harbour | Drain the dinghy before a night check | The bung, a wet sleeve |
| **Chandelier** | Crown | Loosen the anchor in the attic | Attic dust footprints |
| **Garrotte** | Anywhere quiet | Wire or cord from behind | Ligature marks, fibres, a struggle |
| **Blunt force** | Anywhere | A heavy object, close and loud | Cast-off spatter, fracture pattern, a weapon to dispose of |
| **Overdose** | Dorm or infirmary | Sedatives in nightly cocoa | Two mugs, matron's pill count |
| **Lightning ladder** | Church spire | A note sends them up in a storm | The note, the weather timing |
| **Cliff and dog** | Ashby cliff path | Bait the dog near the edge | A bone tied with butcher's twine |

Non-lethal and social paths are just as deep: ruin, expel, frame, blackmail, exile on the ferry, or drive someone off the island with rumours. Sometimes destroying a life is the better kill.

## Emergent stories

No designer wrote these. Each one falls out of routines, perception, rumour and the police pipeline meeting a player's choices.

**The umbrella.** A killer-mode player borrowed Clementine's umbrella in the rain on the way to the boathouse and dropped it in the struggle. Sami matched it; Clementine had no alibi because she'd been sneaking to the rooftop to meet Hale. She was arrested on day 4, and the player ran for her council seat.

**Winifred's notebook.** In detective mode, the AI killer noticed Winifred's lit window over the square. Two nights later she fell down her stairs and her latest notebook was gone. The player found the carbon copies in her bureau, and the last entry named a student out after curfew.

**Blackley on the rock.** Blackley tailed the player onto the causeway at dusk. The player had read the tide table and he hadn't. He spent the night stranded on Gull Rock, missed the lineup, and Moss took him off the case. He came back angrier.

**Nobody died.** A player planted one of Hale's stolen exam papers in Rafferty's locker. Rafferty was expelled, came back drunk to the Drowned Man, and told Felix about the 2014 pool incident. The podcast went national, the task force arrived, and the actual killer on the island panicked and made a mistake.

## Scenarios and story threads

Scenarios are optional set-ups layered onto the same sandbox. They seed a situation and some authored facts, then let the town run.

| Scenario | Set-up | Plays as |
| --- | --- | --- |
| **The Long Night (Lily Carrow)** | The keeper is found dead in a storm; someone is killing the people who covered up Lily's 2006 death. Seven nights, ferry cut off. | Detective or as the avenger; the cover-up and the avenger are reshuffled each seed |
| **Festival** | The three-day Lantern Festival: masks, crowds, dark, the whole island on campus. | A killer's playground or a detective's nightmare |
| **Task Force** | Start at Heat 3 with Moss on the island and two unsolved deaths already on the board. | Killer under pressure from minute one |
| **The 2019 file** | Haruka's sister vanished on a school night. Her trail is still on the island. | Detective thread across the academy and the mine |
| **Free life** | No killer seeded. | Chaos, heists, rivalries, romance drama, pranks, or becoming a killer later |

The Long Night keeps its handwritten core: the keeper who darkened the light, the doctor who signed the certificate, the hotel's sealed Room 9, Lily's undelivered letter, the smugglers' tunnel, and a fairness solver that guarantees the seeded case can be solved.

## Core loops

1. **Live** · class, shift, friends
2. **Watch** · routines, gossip, people
3. **Plan** · journal or corkboard
4. **Act** · kill, sabotage, investigate
5. **Trace** · the world records it
6. **Response** · witnesses, rumour, police

Branches: Response → back to Live: adapt.

**Moment to moment.** Move, look, listen, choose: talk, take, follow, hide, strike, clean, leave. The world answers with a glance, a sound, a trace.

**Daily (about 30 min real per in-game day).** Morning obligations, afternoon clubs and shifts, evening social life, night freedom. Sleep skips; staying up costs stress.

**Long term.** Heat climbs and cools, relationships change, the town remembers. A life runs for weeks of game time until it ends.

## The director and dialogue

![Target tension, a sample killer life](assets/target-tension-curve.png)

*Target tension, a sample killer life. W4: First body found; W5: Task force; W8: Blackley closes in.*

The director never changes the truth; it shapes timing and pressure. It can bring the storm, cut the power, schedule the festival, send a journalist, move an exam, or give you a quiet week to breathe.

Dialogue: key scenes, every character's anchor lines and all facts are handwritten. Open questions are answered from each resident's knowledge, rendered through fact-keyed lines in their voice (“[who] was at [where] around [time]”). An optional generated-phrasing layer can vary wording but only receives locked facts and never invents them; the game runs fully offline without it.

*“You liked that. Don't pretend you didn't.”*

— The inner voice, after a code is broken

## Controls and UI

Controller-first on iPad through Apple's GameController framework: Xbox, PlayStation and MFi pads. Touch is a complete fallback; keyboard and mouse work too.

| Input | Xbox | PlayStation | Action |
| --- | --- | --- | --- |
| **Left stick** | LS | L | Move; click to toggle sneak |
| **Right stick** | RS | R | Camera; click to swap shoulder |
| **Face bottom** | A | Cross | Interact, talk, confirm |
| **Face right** | B | Circle | Back; hold to drop held item or body |
| **Face left** | X | Square | Search, pick up, hide; hold to carry or drag |
| **Face top** | Y | Triangle | Journal (killer) or corkboard (detective) |
| **Left bumper** | LB | L1 | Hold to eavesdrop or tail |
| **Right bumper** | RB | R1 | Torch or lantern |
| **Left trigger** | LT | L2 | Focus: observe, aim, inspect |
| **Right trigger** | RT | R2 | Use item or attack (hold for a deliberate strike); resistance on DualSense where supported |
| **D-pad up** | ↑ | ↑ | Phone: messages, camera, gossip feed |
| **D-pad down** | ↓ | ↓ | Hold for the disguise wheel |
| **D-pad left / right** | ← → | ← → | Cycle held items |
| **Menu** | Menu | Options | Pause |
| **View** | View | Touchpad | Island map and timetable |
| **Vehicles** | RT / LT, LS | R2 / L2, L | Throttle, brake, steer; A to exit |

**Haptics and light bar.** A heartbeat when you're seen, a jolt on impact, rain on the pad. The DualSense light bar shifts with heat: calm blue, amber when watched, red when a witness reports.

**Journal and corkboard.** A snap grid: A picks a card, the stick snaps to a neighbour, A ties a thread. LB/RB switch boards (people, places, time, objects); LT zooms.

**Dialogue.** Portrait close-up, D-pad topics including any person, place, object or time; X presses, Y presents evidence.

**Inventory and disguises.** Category tabs on LB/RB, A inspects, the right stick rotates the 3D item. The disguise wheel shows who it fools and from how far.

**Touch fallback.** Virtual stick and context buttons; Apple Pencil for notes on the corkboard.

## Progression, saves and seeds

- A life is a save: the island's full state, history and relationships persist.
- Every new life starts from a seed: cast secrets, rivalries, the hidden killer and weather all reshuffle.
- Killer lives export as “solve my murder” QR codes so she and William can hunt each other's crimes.
- Unlocks: identities, starting codes, scenarios, disguises, methods.
- A town memory option: carry the island's scars (graves, closed shops, a sacked teacher) into the next life.

## Art direction

Semi-realistic and grounded, in the family of GTA V and Hitman (Agent 47): believable people with realistic proportions and faces, real materials (wet asphalt, brick, concrete, worn wood), rain-soaked streets, fog and lighting that carries the horror. No neon and no cyberpunk look. The UI is bold and minimal: strong type, black and arterial red, hard cuts. The same direction applies to Redhook and to the Blackwater Cove island chapter.

| Swatch | Hex | Role |
| --- | --- | --- |
| **Deep Sound** | `#0E1A22` | Night water, shadow floor |
| **Wet Slate** | `#2B3640` | Roofs, cliffs, UI panels |
| **Sea Fog** | `#6E7F8A` | Fog, distance, daylight |
| **Uniform Navy** | `#1F2A4A` | Academy uniforms, the council |
| **Bone** | `#D9D2C3` | Paper, skin, foam |
| **Lantern** | `#E8A33D` | Warm light; the festival |
| **Arterial** | `#9E1B1B` | Blood, the red thread, danger |

**Violence.** Weighty and graphic at Full: wounds by weapon type, readable spatter patterns, blood that pools, soaks clothing and tracks under shoes. Spatter is both horror and forensic data, so it's simulated, not decorative.

**Light.** Torches and lanterns as hero lights; the lighthouse beam as a moving searchlight; festival lanterns; total dark in the woods and mine.

**Weather.** Rain sheets, puddles, wind in washing lines, height fog, storms that change everything.

**Post.** Colour grading per location with a LUT, restrained bloom, vignette and subtle film grain; all switchable. Heavy depth of field is skipped on the iPad.

| Choice | Real-time 3D (chosen) | Top-down 2D |
| --- | --- | --- |
| **Immersion** | Fog you walk into, rooms you're trapped in | Readable but distant |
| **Systemic play** | Climbing, hiding, line of sight are natural | Needs abstraction |
| **Forensics** | Spatter in 3D space is a real puzzle | Flattened |
| **Cost** | Higher | Lower |

#### Achieving the look on the M5 iPad

How the semi-realistic look is achieved on the M5 iPad. GTA V and Hitman are built for consoles and PCs, so Hyde copies their tricks at a smaller scale rather than their budgets (from the companion research doc):

| Technique | How Hyde uses it |
| --- | --- |
| **Baked lighting** | No Lumen on iOS, so streets and interiors use baked lightmaps, precomputed visibility and reflection captures per street segment and per interior, with only a few dynamic lights. On a Mac, bake with CPU Lightmass; GPU Lightmass needs Windows. Decide Mobile Forward or Mobile Deferred in week one: Epic suggests Mobile Forward for baked-lighting projects. |
| **Megascans and one material library** | Megascans (free on Fab), Poly Haven and ambientCG at 1K feed 6 to 10 master materials (brick, concrete, asphalt, plaster, metal, glass, wood, fabric) with tint and dirt masks; 2K only for hero props and faces. |
| **MetaHuman and LODs** | MetaHuman for the named residents at Epic's iOS spec: LOD 3, hair cards, textures up to 2048, after a week-one spike of 15 MetaHumans on the iPad. Every realistic mesh gets 2 to 3 manual LODs, because Nanite is not supported on iOS; the crowd uses lighter reskinned bodies. |
| **Decals** | Grime, cracks, puddles and blood as decals: the cheapest way to make kit geometry look lived-in, and the same decals feed the forensics system. |
| **Colour grading** | A LUT per location (street, apartment, precinct, subway) with restrained bloom, vignette and grain: the cheapest premium signal. One art bible of GTA V street and Hitman interior reference stills keeps every asset consistent. |
| **Budgets** | Stay inside Epic's mobile guideline of at most 700 draw calls and 500,000 triangles per view; hero spaces get the polish, the rest is kit-bashed and fogged. |

Sources: [mobile performance guidelines](https://dev.epicgames.com/documentation/unreal-engine/performance-guidelines-for-mobile-devices-in-unreal-engine), [mobile rendering features](https://dev.epicgames.com/documentation/en-us/unreal-engine/mobile-rendering-features-reference-for-unreal-engine), [CPU Lightmass](https://dev.epicgames.com/documentation/en-us/unreal-engine/using-cpu-lightmass-in-unreal-engine), [MetaHuman LOD specification](https://dev.epicgames.com/documentation/en-US/metahuman/platform-support-and-lod-specifications-for-metahumans), [Megascans on Fab](https://www.fab.com/sellers/Quixel); the companion research doc has the full checklist.

## Audio direction

- Mostly diegetic: wind, rain on slate, corridors full of chatter that drops when you walk in.
- Silence as a weapon: the world goes quiet before the worst moments.
- Combat audio is close, wet and physical.
- Campus music: the bell schedule, the festival band, a choir.
- A low pulse when someone is watching you; it builds as their suspicion grows.
- Spatial audio for AirPods: footsteps behind you in the fog.

## How a life ends

| Role | Ending | Condition |
| --- | --- | --- |
| **Killer** | The Ghost | You stop. Nobody ever knows. |
| **Killer** | The Legend | The town blames the Lady in the Water for everything. |
| **Killer** | Scapegoat | Someone else is convicted, and you live with it. |
| **Killer** | The Ferry | You leave the island before they close in. |
| **Killer** | Caught | Arrest, interrogation, a cell on the mainland. |
| **Killer** | Blackley | He was right, and he got there first. |
| **Detective** | Closed | The right person is convicted on evidence that holds. |
| **Detective** | Wrong man | You convict the wrong person; the killing doesn't stop. |
| **Detective** | Next on the list | The killer gets to you first. |
| **Either** | Endless | Keep living. |

## Content, gore and settings

M-rated and unflinching by design: graphic violence, blood and wounds, body disposal, obsession, paranoia, cruelty, dark family secrets, and consequences that hurt. There is no sexual content anywhere in the game. Every character on the cast and every generated student is an adult.

| Setting | Options | Default |
| --- | --- | --- |
| **Gore** | Off / Stylised / Full | Full |
| **Jump scares** | On / Off | On |
| **Violence presentation** | Shown / Cut away | Shown |
| **Photosensitivity** | Lightning and flashes on / reduced | On |

- Full controller remapping, hold-to-toggle options, a one-handed preset.
- Subtitles with speaker and direction; captions for screams, footsteps and the bell.
- Evidence uses shapes and icons as well as colour.
- Pause anywhere; a slower day-length option.
- Text size, a dyslexia-friendly font option, high-contrast UI.

## Personal touches

*[SISTER] is a placeholder for her name*

This game has one player. These touches make it hers.

| Touch | How it works in the game |
| --- | --- |
| **Her place on the island** | A boat, a club room or a dorm named after her, e.g. the academy rowing boat “The [SISTER]”, or the [SISTER] Room in the old observatory. |
| **A character in her honour** | A sharp-eyed student called [SISTER] who is the detective's best informant, or the most dangerous rival a killer can have. |
| **Messages from her brother** | Twelve hidden notes signed “W” in lockers, bottles, behind loose bricks, under the bell and in the mine. Collect them all and they spell a letter from William. |
| **Inside-joke easter eggs** | Her favourite horror films as posters in the dorm, her pet as the Ashby dog, family jokes in resident lines, her favourite songs on the pub jukebox. |
| **Birthday seed** | On her birthday the island throws her a party at the academy, with one last mystery: who stole the cake? |
| **Holiday seeds** | A Christmas seed with snow on the causeway and carol singers who know too much, and a Halloween seed where the festival runs all night. |
| **Secret ending** | Only unlockable on her iPad with her name entered at first launch, after all twelve notes are found. The fog lifts, the ferry arrives, and the captain is William. |
| **Credits** | Her name first as “Lead detective and chief tester”, with a photo of the two of them at the end. |
| **A starter seed** | Her first life uses her birth date as the seed number. |

> **Keep it secret.** Hide the personal content behind a flag in a data asset so William can test without spoiling it, and ship it only in her build.

## Engine and tech architecture (Unreal Engine 5)

> **Rendering reality on iPad, checked against Epic's UE 5.9 docs in December 2026.** Lumen does not work on iOS or iPadOS. The desktop renderer on iOS is Beta and Epic does not recommend shipping with it. Nanite has no documented iOS support. The ship plan is the mobile deferred renderer with baked lighting plus dynamic hero lights; the desktop renderer stays an experiment for the M5.

| Need | UE5 choice | Notes |
| --- | --- | --- |
| **Renderer** | Mobile deferred on Metal; Vulkan on Android | Desktop renderer only as an experimental Ultra tier |
| **Lighting** | Baked GI with CPU Lightmass on William's Mac (GPU Lightmass needs Windows), light scenarios for day, dusk, night, storm, festival | Movable torches, lanterns and the beam with budgeted shadows |
| **Fog, rain, blood** | Height fog, local fog volumes, Niagara rain and splashes, Niagara blood with decals that persist | Spatter as simulated decals the forensics system reads back |
| **World** | One World Partition level with small cells; interiors stream at doors | The academy is the densest cell |
| **Named residents (about 40)** | Characters driven by StateTree with Smart Objects for desks, beds, lockers, stools, boats | Full animation near the player |
| **Students (about 280)** | Mass Entity crowds with LOD, promoted to full characters when they matter | Corridors, assemblies, the festival |
| **Simulation core** | A C++ world subsystem with a fixed, seeded, deterministic tick | Needs, memory, rumour, perception, heat, evidence, the killer AI, the fairness check |
| **Police AI** | A StateTree investigation director running the evidence pipeline | Shares data with the player's corkboard |
| **Perception** | AI Perception for line of sight and hearing, fed into the sim's witness model | Confidence from light, fog, distance, attention |
| **Abilities** | Gameplay Ability System + Gameplay Tags | Tags are object properties; abilities are verbs |
| **Physics** | Chaos for props, falls, ragdolls, boats; a few hero breakables | Bodies are carryable physics objects |
| **Input and UI** | Enhanced Input contexts; CommonUI for controller focus | Corkboard, journal, dialogue, inventory |
| **Characters** | Semi-realistic rigs on a shared skeleton: MetaHuman for the named residents at the iOS spec (LOD 3, hair cards, 2048 textures), lighter reskinned bodies for the crowd | Generated residents from modular parts; manual LODs, because Nanite is not supported on iOS |
| **Audio** | MetaSounds, Audio Modulation | Spatialised |
| **Controller extras** | A small Objective-C++ plugin over GCController for DualSense light bar, triggers and haptics on iOS | Degrade to standard rumble |

| Component | Detail |
| --- | --- |
| **Content data** | Data Assets, DataTables |
| **Sim core (C++)** | fixed tick, seeded |
| **Police AI** | investigation |
| **Killer AI** | hidden routine |
| **World actors** | StateTree, Mass, GAS |
| **UI** | CommonUI |
| **Save and replay** | snapshot + action log |

Data flow: Content data → Sim core (C++); Sim core (C++) → World actors (intents); World actors → Sim core (C++) (events); Police AI → Sim core (C++); Killer AI → Sim core (C++); Sim core (C++) → UI; Sim core (C++) → Save and replay.

**Blueprints vs C++.** C++: sim core, evidence, police and killer AI, save and replay, GAS base classes, the controller plugin. Blueprints: interactions, abilities, UI, level scripting, tuning.

**Simulation tick.** Named residents near you tick at 10 Hz; distant ones once per game minute; crowds through Mass LOD. Integer time and seeded RNG keep lives reproducible.

**Saves.** A snapshot every in-game hour plus the action log. Crime scenes, decals and bodies are part of the snapshot.

```json
{
  "id": "eliot_crane",
  "group": "academy",
  "schedule": [["06:00", "academy.pool"], ["09:00", "academy.class_3b"], ["22:00", "academy.rooftop"]],
  "traits": { "bravery": 0.7, "gossip": 0.4, "greed": 0.6 },
  "secrets": [{ "id": "sells_papers", "evidence": ["hale.ledger.p14", "locker_212.envelope"] }],
  "voice": { "register": "posh_easy", "tics": ["mate", "relax"] }
}
```

| Budget | iPad Pro M5 (lead) | Android high | Android low |
| --- | --- | --- | --- |
| **Frame rate** | 60 fps; 120 Hz ProMotion for menus and the corkboard | 60 fps | 30 fps |
| **Render resolution** | Native or 0.85× with temporal upscaling | 0.75× | 0.6× |
| **Shadowed movable lights** | 4 | 2 | 1 |
| **Named residents fully animated** | 40 | 24 | 12 |
| **Crowd agents visible** | 150 | 80 | 40 |
| **Persistent blood decals** | 2,000 | 800 | 300 |
| **Memory target** | Under 3 GB | Under 2 GB | Under 1.5 GB |
| **Sim cost per frame** | Under 2.5 ms | Under 3 ms | Under 3.5 ms |

All budgets are targets to validate on device in the vertical slice; device profiles drive the Android tiers.

1. **Build on the Mac.** UE5 with Xcode on William's Mac; sign with his Apple Developer account.
2. **Install on her iPad.** A development build straight from Xcode to her registered iPad, or a private TestFlight build with her as the only tester.
3. **Updates.** New TestFlight builds (each lasts 90 days) bring new scenarios and surprises.
4. **Android (optional).** A signed APK sideloaded onto any Android device in the family.

|  | Unreal Engine 5 (pick) | Unity 6 | Godot 4 |
| --- | --- | --- | --- |
| **Atmosphere tools** | Best: Niagara, MetaSounds, lighting | Good with URP and add-ons | Good on desktop, thinner on mobile |
| **iPad rendering** | Mobile deferred; no Lumen or Nanite on iOS | URP is mature on iOS | Metal backend is newer |
| **Systemic gameplay** | GAS, StateTree, Smart Objects, Mass built in | Build or buy | Build it yourself |
| **Iteration speed** | Slow C++ builds, heavy editor | Fast C# | Fastest |
| **Build size** | Largest | Medium | Smallest |

Licensing: Unreal is free to use, and its royalty (5% above $1M lifetime gross, checked December 2026) never applies to a private gift.

| Why Unreal | Risks with Unreal |
| --- | --- |
| **+** Best tools for fog, light, blood and sound. **+** GAS, StateTree, Smart Objects and Mass fit a living-town sandbox. **+** Scales from the M5 iPad down to Android. | **–** Large builds and long cook times. **–** Slow iteration: C++ rebuilds on a Mac. **–** Mobile quirks: shader hitches, Metal-specific bugs, lighting rebuilds. **–** No Lumen on iPad, so the look must work with baked light. |

## Scope plan

*Durations are estimates for one developer with AI help plus bought assets*

| Phase | Time | Contents | Exit test |
| --- | --- | --- | --- |
| **Vertical slice** | 12–14 weeks | Two blocks of Redhook: the Corliss College building, a brownstone row and the diner on Cutter's Row; about 15 residents; both roles; student identity; 8 methods; blood and spatter; basic forensics and corkboard; patrol officers and Heat 0–2; controller support; TestFlight | She plays a killer week and a detective case on the iPad and wants more |
| **MVP** | +6 months | The full Redhook slice (roughly 6 to 10 blocks, Ravenhill Park, the waterfront, one subway line); 40 residents and Mass pedestrians; 4 identities; codes; 20 methods; disposal routes; Heat 0–4 with the homicide squad and the press; lab, warrants, interrogation; the adaptive killer; saves; personal touches | 100 generated lives play without dead ends; 60 fps on M5 |
| **Full** | +6–9 months | Blackwater Cove as the ferry-trip island chapter, with the Festival and the Long Night scenarios; all identities; 35+ methods; Heat 5 manhunt; traps and informants; all scenarios; QR seeds; accessibility pass; Android tiers | Android high and low hit budget |

Updated for Redhook as the main setting: the vertical slice and the MVP are built in the city, and the Blackwater Cove island chapter moves to the full game. Suggested: the city needs more art than the island did, so re-check these durations after the vertical slice.

## Production: resources, agents and skills

> **Suggested.** This section proposes how William can build and manage a game this large with a small AI-assisted team. The tools, links and engine facts come from the companion research doc; the agent team, skills and governance are proposals to accept, change or cut.

### Resources

#### Engine documentation

| Doc | Why it matters for Hyde | Link |
| --- | --- | --- |
| **UE 5.9 release notes** | iOS minimums (iOS 17, Xcode 26.1.1), Unreal MCP, plugin status | [Epic docs](https://dev.epicgames.com/documentation/unreal-engine/unreal-engine-5-9-release-notes) |
| **iOS, iPadOS and tvOS quick start** | Setting up the Xcode project and signing | [Epic docs](https://dev.epicgames.com/documentation/unreal-engine/ios-ipados-tvos-quick-start-guide-for-unreal-engine) |
| **Packaging iOS projects** | Shipping builds for her iPad | [Epic docs](https://dev.epicgames.com/documentation/unreal-engine/packaging-ios-projects-in-unreal-engine) |
| **Mobile rendering features reference** | Mobile Forward versus Deferred with baked lighting | [Epic docs](https://dev.epicgames.com/documentation/en-us/unreal-engine/mobile-rendering-features-reference-for-unreal-engine) |
| **Performance guidelines for mobile devices** | 700 draw calls and 500,000 triangles per view | [Epic docs](https://dev.epicgames.com/documentation/unreal-engine/performance-guidelines-for-mobile-devices-in-unreal-engine) |
| **Mass Entity overview** | Crowds and pedestrians | [Epic docs](https://dev.epicgames.com/documentation/unreal-engine/overview-of-mass-entity-in-unreal-engine) |
| **Mass Gameplay overview** | Mass crowds, MassStateTree, MassSmartObjects (Experimental) | [Epic docs](https://dev.epicgames.com/documentation/en-us/unreal-engine/overview-of-mass-gameplay-in-unreal-engine) |
| **StateTree overview** | Resident, police and killer behaviour | [Epic docs](https://dev.epicgames.com/documentation/unreal-engine/overview-of-state-tree-in-unreal-engine) |
| **Smart Objects overview** | Benches, stools, desks, beds, lockers | [Epic docs](https://dev.epicgames.com/documentation/en-us/unreal-engine/smart-objects-in-unreal-engine---overview) |
| **World Partition HLOD** | Proxies for outer blocks and later expansion | [Epic docs](https://dev.epicgames.com/documentation/unreal-engine/world-partition-hierarchical-level-of-detail-in-unreal-engine) |
| **HLOD overview** | Merged and approximated proxies for distant buildings | [Epic docs](https://dev.epicgames.com/documentation/unreal-engine/hierarchical-level-of-detail-overview-in-unreal-engine) |
| **Visibility and occlusion culling** | Precomputed visibility, ideal for a small closed level | [Epic docs](https://dev.epicgames.com/documentation/unreal-engine/visibility-and-occlusion-culling-in-unreal-engine) |
| **PCG generation modes** | Placing clutter, window rows and street props (production-ready since 5.7) | [Epic docs](https://dev.epicgames.com/documentation/unreal-engine/using-pcg-generation-modes-in-unreal-engine) |
| **MetaHuman platform and LOD specifications** | The iOS spec: LOD 3, hair cards, 2048 textures | [Epic docs](https://dev.epicgames.com/documentation/en-US/metahuman/platform-support-and-lod-specifications-for-metahumans) |
| **Game Animation Sample (Motion Matching)** | Free locomotion library with 500+ animations; test Motion Matching CPU cost on the iPad | [Epic docs](https://dev.epicgames.com/documentation/unreal-engine/game-animation-sample-project-in-unreal-engine) |
| **Unreal MCP in Unreal Editor** | Lets Cursor and other agents drive the editor (Experimental) | [Epic docs](https://dev.epicgames.com/documentation/unreal-engine/unreal-mcp-in-unreal-editor) |
| **Profiling iOS projects with native tools** | Perf captures on the device | [Epic docs](https://dev.epicgames.com/documentation/unreal-engine/profiling-ios-projects-with-platformnative-tools) |
| **Gauntlet automation framework** | Soak tests and automated runs on builds | [Epic docs](https://dev.epicgames.com/documentation/unreal-engine/gauntlet-automation-framework-overview-in-unreal-engine) |

Note from the research: for a slice this small it recommends one persistent level without World Partition (precomputed visibility, HLOD for the outer blocks, streamed interior sublevels), keeping World Partition for a later, larger map. This document's Redhook notes use World Partition; settle it in the week-one iPad spike.

#### Free asset sources

| Source | Use | Link |
| --- | --- | --- |
| **Megascans on Fab** | Photoscanned surfaces, decals, vegetation: the backbone of the grounded look | [Fab listing](https://www.fab.com/sellers/Quixel) |
| **City Sample Buildings** | Free modular modern and classic building modules (needs LOD and atlas work for iOS) | [Fab listing](https://www.fab.com/listings/008fe959-5511-428e-93bd-f99b1179f6d5) |
| **PurePolygons Modular Building Set** | Free modular city kit | [Fab listing](https://www.fab.com/listings/474a0598-ed86-40b6-baa1-c801d96ef4ab) |
| **MetaHuman** | Free hero faces, rendered in Unreal | [unrealengine.com](https://www.unrealengine.com/en-US/metahuman) |
| **Mixamo** | Free locomotion and reactions | [mixamo.com](https://www.mixamo.com/) |
| **Poly Haven** | CC0 textures, HDRIs and models | [polyhaven.com](https://polyhaven.com/license) |
| **ambientCG** | CC0 tileable PBR materials | [docs.ambientcg.com](https://docs.ambientcg.com/license/) |
| **Sonniss GDC audio** | Royalty-free ambience, footsteps, impacts | [sonniss.com](https://sonniss.com/gameaudiogdc/) |
| **Freesound** | One-off sounds (avoid NC licences) | [freesound.org](https://freesound.org/help/faq/) |
| **Fab Limited-Time Free** | Modular Subway Tunnels and NPC Eyes Sight System PRO are free until 15:59 Copenhagen time on 15 Dec 2026; free forever once claimed | [Fab listing](https://www.fab.com/limited-time-free) |

#### Asset pipeline: Tripo, then Blender, then Unreal

| Step | What happens |
| --- | --- |
| **1. Source first** | Check Megascans, the free kits and Poly Haven before generating anything. |
| **2. Tripo (primary AI tool)** | William already has Tripo. Generate one-off props and landmark pieces from a reference image; use Tripo's retopology option where it helps. Record the plan and licence of each output (free-plan outputs are public and non-commercial; Pro gives private models). |
| **3. Blender cleanup** | Apply transforms in metres, remove floating geometry, Merge by Distance, retopologise (Decimate, or Instant Meshes for organic shapes), UV unwrap, bake normal, AO and base colour, set the pivot at the base, export FBX with LODs. About 15 to 30 minutes per asset (research estimate). |
| **4. Unreal** | Collision, LOD screen sizes, lightmap UVs, plug into the master materials, place a reflection capture, and test on the iPad with the colour grade on. |
| **5. Quality bar** | Ships only if the silhouette reads at play distance, triangles are in budget (props a few thousand, hero props up to about 10k) with 2 to 3 LODs, topology is clean, textures have no baked shadows or logos, and it sits right next to a Megascans asset in iPad lighting. |

Links: [Tripo pricing and plans](https://www.tripo3d.ai/pricing), [Tripo terms](https://www.tripo3d.ai/terms), [Blender](https://www.blender.org/), [Instant Meshes](https://github.com/wjakob/instant-meshes)

#### Version control

| Option | Facts | Link |
| --- | --- | --- |
| **Diversion** | Cloud version control, free for the first 5 users with 100 GB and 5 repositories for indies, free Fab plugin, no server upkeep | [diversion.dev](https://www.diversion.dev/indie-pricing) |
| **Perforce P4** | Free for up to 5 users and 20 workspaces, self-hosted; native Unreal integration and file locking | [perforce.com](https://www.perforce.com/products/p4/pricing) |
| **Git on GitHub (code only)** | C++, config and docs where the coding agents work; do not put the binary Content folder in Git LFS | [GitHub docs](https://docs.github.com/en/billing/concepts/product-billing/git-lfs) |

Suggested: Diversion for zero server work, or Perforce for the standard Unreal setup if a cheap always-on machine is available. Code stays in Git either way, so the coding agents can work on it.

#### Build and delivery

| Piece | Role | Link |
| --- | --- | --- |
| **Xcode on William's Mac** | Build, sign and archive the iOS package (Xcode 26.1.1 recommended for UE 5.9) | [Epic docs](https://dev.epicgames.com/documentation/unreal-engine/ios-ipados-tvos-quick-start-guide-for-unreal-engine) |
| **Apple Developer account** | William already has one, so there is no programme fee in the budget | [Apple docs](https://developer.apple.com/help/account/devices/devices-overview/) |
| **Ad hoc install** | Register her iPad's UDID once; no 90-day clock (the research's first choice) | [Apple docs](https://developer.apple.com/help/account/devices/devices-overview/) |
| **Internal TestFlight** | She is added as an App Store Connect user; no Beta App Review; builds expire after 90 days. Avoid external TestFlight and the App Store | [Apple docs](https://developer.apple.com/help/app-store-connect/test-a-beta-version/testflight-overview/) |

> **Companion document.** "Hyde: assets, AI tools and production solutions" holds the full asset lists, prices, licences, AI tool comparisons and solution notes behind this section. Treat it as the reference for anything bought, downloaded or generated.

### Proposed AI agent team

Suggested: ten agent roles, each with a clear lane. William stays the director and approves every merge and design change.

| Agent role | Responsibilities | Inputs and outputs | Tools | Skills used |
| --- | --- | --- | --- | --- |
| **Producer / Director** | Plans milestones, keeps the GDD as the source of truth, breaks work into tasks, runs the weekly review | In: GDD, decision log, William's feedback. Out: milestone plan, task board, weekly report | Grok Bot teammate; GitHub Projects | GDD change control; playtest bug triage; writing plans before code |
| **Systems Architect** | Owns the module structure, sim core interfaces, save format and data assets | In: GDD systems sections. Out: architecture notes, interfaces, C++ skeletons | Cursor cloud agents on GitHub | Writing plans before code; save-system migration; decision log |
| **AI and simulation engineer** | Witness perception and memory, rumour, police investigation, Mass crowds and StateTree behaviours | In: systems spec, resident data. Out: sim code, StateTrees, soak tests | Cursor cloud agents; Unreal MCP | NPC witness behaviour authoring; test-driven development |
| **Gameplay engineer** | Killer and detective loops, combat, the gore and wound system, interactions | In: loop specs, verbs and tags. Out: gameplay code, Blueprints, abilities | Cursor cloud agents; Unreal MCP | Gore decal and evidence authoring; test-driven development |
| **Case and narrative generator designer** | The seeded case generator, scenario facts, dialogue anchors and fact-keyed lines | In: cast, scenarios. Out: generator data, fairness checks, dialogue tables | Cursor cloud agents | Systematic debugging; verification before done |
| **Environment and level builder** | Builds the Redhook blocks from kits, PCG for clutter, streamed interiors | In: block plans, kits, assets. Out: block sublevels, PCG graphs | Unreal MCP on William's Mac | Redhook block-building recipe; perf capture and budget check |
| **Asset pipeline and tech artist** | Tripo to Blender to Unreal, LODs, master materials, the quality bar, licence log | In: reference images, Tripo outputs. Out: game-ready assets, licence sheet | Tripo, Blender, Unreal MCP | Tripo-to-UE asset import and quality checklist |
| **iPad performance and build engineer** | Device profiles, budgets, perf captures, signing, ad hoc and TestFlight builds | In: nightly builds. Out: perf reports, installable builds | Xcode, Unreal profiling, Grok Bot teammate for reports | UE5 iOS build and TestFlight deploy; perf capture and budget check on iPad |
| **Audio and VO agent** | Ambience, sound effects, placeholder voices, the music and bell schedule | In: scene list, script lines. Out: audio assets, MetaSound setups | Free libraries in the companion doc | Verification before done |
| **QA and verification agent** | Automated tests, soak and determinism tests, playtest scripts, perf captures, bug triage | In: builds, test plans. Out: test results, bug reports | Unreal Automation and Gauntlet; Cursor cloud agents | Playtest bug triage; systematic debugging; verification before done |

#### How the agents work

- Code: Cursor cloud agents work on the GitHub repo (C++, config, docs, tests) through branches and pull requests that William merges.
- Editor work: the Unreal MCP server on William's Mac lets an agent in Cursor spawn actors, build Blueprints, author materials, profile and run automation tests. It is Experimental, so changes are reviewed in the editor before they are kept.
- Coordination: Grok Bot teammates keep the task board, the decision log, weekly reports and reminders.
- William's existing assistants are available as helpers: GameDEV (game development), Studio (design) and Compass (strategy).

### Skills and playbooks to create

Suggested: each playbook is a short written recipe the agents follow every time, stored in Docs/ and improved after each use.

| Skill or playbook | What it covers |
| --- | --- |
| **UE5 iOS build and TestFlight deploy** | Package a Shipping build, sign, archive in Xcode, install ad hoc or through internal TestFlight, and record the build number |
| **Tripo-to-UE asset import and quality checklist** | The five pipeline steps above, the quality bar and the licence log entry |
| **Redhook block-building recipe** | Blockout, kit placement, PCG clutter, shared materials, HLOD, precomputed visibility, interior sublevels, perf check |
| **NPC witness behaviour authoring** | Adding a resident: schedule, Smart Objects, perception settings, memory and rumour traits, voice anchors, tests |
| **Gore decal and evidence authoring** | Wound and blood decals that are also forensic data: decay, luminol, the gore setting changing only rendering |
| **Perf capture and budget check on iPad** | Scripted flythrough, frame time, draw calls and triangles against the budgets, report and regression flag |
| **Save-system migration** | Versioned save format, migration steps, save and load round-trip test |
| **Playtest bug triage** | Turn William's and his sister's notes into reproducible bugs with severity and owner |
| **GDD change control** | How a change to the design is proposed, approved by William, logged and reflected in tasks |

#### Existing practices to adopt

- Test-driven development for sim and gameplay code
- Systematic debugging: find the root cause before fixing
- Writing a plan before code for every non-trivial task
- Verification before claiming done: run it, test it, show it
- A decision log for every design and tech choice
- Parallel agents for independent tasks, one owner per file or map

### Workflow and governance

Suggested repository and folder structure:

```text
hyde/
  Source/      C++: sim core, AI, police, save, controller   Git
  Config/      project and device-profile settings           Git
  Plugins/     in-house plugins                              Git
  Tests/       automation, Gauntlet soak, determinism        Git
  Docs/        GDD, decision log, art bible, playbooks       Git
  Content/     maps, block sublevels, assets, Blueprints     Diversion or Perforce
  ArtSource/   Tripo exports, Blender files, references      Diversion or Perforce
```

| Area | Proposal |
| --- | --- |
| **Branching and merges** | Code: short-lived branches and pull requests into main, reviewed by William. Binary assets: exclusive file locks in Diversion or Perforce, one owner per map or asset at a time, never merge a .uasset; each Redhook block is its own sublevel so agents do not collide. |
| **Task tracking** | One board (GitHub Projects) with columns To do, Doing, Review, Done; every task links the GDD section it serves and carries a milestone label. |
| **Milestone cadence** | Vertical slice (12 to 14 weeks), then MVP (+6 months), then the full game (+6 to 9 months), as in the Scope plan. Inside the slice, follow the research phases: iPad spike (1 week), block blockout (3), residents (4), killer loop (4), detective loop (4), police and gossip (3), dialogue and polish (3). Those estimates add up to about 22 weeks for one developer with coding agents, longer than the Scope plan, so use the research cut list if the slice runs late. |
| **Definition of done** | Meets the GDD, has tests where it has logic, passes the automation suite, stays inside iPad budgets on device, is reviewed by William or the owning agent, and the decision log and GDD are updated. |
| **Weekly review with William** | A short report from the Producer agent: what shipped, a build on the iPad, perf numbers, open decisions, risks, and next week's plan; William approves or redirects. |

#### Risk controls

| Risk | Control |
| --- | --- |
| **Agent mistakes** | Small tasks, plans before code, tests and pull requests, Unreal MCP changes reviewed in the editor, nothing merged without verification |
| **Binary merge conflicts** | File locks, one owner per asset or map, block sublevels, no binary Content in Git |
| **iPad perf regressions** | Nightly perf capture on the device against the budgets; any regression blocks the milestone until fixed |
| **Design drift** | The GDD is the source of truth; changes go through GDD change control and the decision log |
| **Licence mistakes** | A licence log for every asset and AI output; no Hunyuan3D (its licence excludes the EU) |

## Risks

| Risk | Why | Mitigation |
| --- | --- | --- |
| **Unbounded scope** | A living city plus two roles is huge | One compact city slice (6 to 10 blocks), later expansion through World Partition, a fixed verb set, systems over scripts, phase exit tests |
| **Open-ended questions** | Players ask anything | Fact-keyed answers from each resident's knowledge, plus handwritten anchors |
| **Killer AI balance** | Too clever feels unfair, too dumb is boring | Cunning and appetite dials; the fairness check on traces |
| **Police AI balance** | Too fast ends lives early, too slow kills tension | Lab delays, warrant friction, a heat cooldown, the director |
| **Emergence breaks scenarios** | Residents die or leave at the wrong time | Scenario facts have backup carriers |
| **iPad performance** | Crowds, traffic, rain, vertical streaming, persistent blood decals | Mass LOD, decal budgets, profile on device from week 2 |
| **Unreal iteration** | Slow builds, big packages | Sim logic in a plain C++ module with unit tests outside the editor |
| **Determinism** | Replays and QR codes must match | Integer sim time, seeded RNG, no physics-driven evidence logic |
| **Controller extras on iOS** | Light bar and triggers may need native code | Small plugin; degrade to standard rumble |

## New proposals (Suggested)

> **Suggested.** The environments that follow are new proposals. They were not in the original Blackwater Cove Page and are offered for William to accept, change or cut, as further settings beside Redhook and the Blackwater Cove chapter. The last section records the chosen title, Hyde, and keeps the other candidates as considered alternatives.

## Other environments (Suggested)

Suggested: the settings below are new proposals that are not in the original Page. Each one keeps the same sandbox rules (the living town, the double life, witnesses, heat and the police, one evidence engine for both roles) and changes the place, the people and the systems that make that place dangerous. All residents are adults, there is no sexual content, and gore follows the same settings as the main game.

| Environment | Setting | The twist | Hides things in |
| --- | --- | --- | --- |
| **St Wenna's Sanatorium** | A snowed-in hilltop clinic on a high moor | Nobody believes a patient | Snow, sedation, paperwork |
| **Hollin Water** | A drowned village under a shrinking reservoir | The water gives back what it took | Silt, drought, the valve tower |
| **The Marlowe Winter Quarters** | A circus wintering in a dead mill town | Murder dressed as a stunt gone wrong | Rigging, greasepaint, the menagerie |
| **Lachance Parish** | A stilt-house bayou town in hurricane season | Heat rots every alibi | Swamp, kin, the funeral home |
| **Cinder Flats** | A dying desert crossroads on an old highway | Nowhere to hide in daylight | Dust, distance, strangers who drive away |
| **RMS Corvina** | An ocean liner on a winter crossing | The voyage ends at port, and so does the case | Class decks, the sea, the stokehold |

### St Wenna's Sanatorium

*Nobody believes a patient.*

Suggested: A granite sanatorium on a high, treeless moor, built long ago for consumptives and now a private rest clinic where wealthy families send adult children, burnt-out heirs and inconvenient relatives to be quietly forgotten. Snow closes the single moor road for weeks and ices the telephone line. Patients, nurses, orderlies and a celebrated director share one building with a ward nobody visits. Everyone is medicated, watched and logged, and nobody believes what a patient says.

#### Key locations

- The east-wing wards and the night station with its clock-in board
- The hydrotherapy baths and the steam room
- The closed West Ward, the old isolation wing
- The dispensary and its double-locked drug cabinet
- The morgue and the chapel of rest
- The boiler house, the laundry and its chutes
- The moor: peat cuttings, a granite tor, standing stones, a frozen tarn
- The gatehouse lodge and the one road out

| Role | How play changes here |
| --- | --- |
| **Killer** | Play an orderly, a nurse, a kitchen porter or a patient. A patient has perfect cover, because nobody trusts what a patient saw, but is locked in at night and searched; staff carry keys, but every round is punched on the clock-in board. Medication is the signature weapon: swap pills, skip a dose to make someone erratic so a death reads as suicide, or sedate a witness into a fog. Bodies go into the boiler, the peat or the clinic's own paperwork. |
| **Detective** | Play a visiting asylum inspector, or a patient who knows she is not mad. Testimony is weighted by diagnosis, so the detective must overturn the credibility flag on a patient before her statement counts. Medical charts, the dispensary ledger and the night-station logbook form the evidence spine. The snow keeps the mainland police away until the thaw, so the case is yours alone. |

#### Systemic hooks

- Sedation meter per resident: dosed people are unreliable witnesses and easy victims
- Credibility system: diagnoses and staff notes make any patient's testimony doubtful until disproved
- Snow cover records every footprint until fresh snowfall wipes it
- The thaw is a countdown that brings the police and uncovers what the snow hid
- Locked-ward timers: doors open and close on a schedule the killer can learn

#### Mood and art direction

White-out exteriors, sodium lamps on tiled corridors, steam rising from the baths, peeling green gloss paint, enamel and rust. Palette: snow white, bile green, iodine brown and one red emergency lamp. Sound: radiators knocking, a gramophone in the day room, a trolley wheel that squeaks down an empty corridor.

### Hollin Water

*The water gives back what it took.*

Suggested: A valley that was flooded decades ago for a city reservoir. The old village of Hollin lies under the water; the new one clings to the dam above it. This summer a drought is dropping the level week by week, and the drowned church roof, the old lanes and everything people sank down there are rising back into the air. Old crimes and new ones surface side by side.

#### Key locations

- The dam crest, the valve tower and the spillway
- The drowned village, emerging street by street: church, schoolhouse, graveyard
- The waterworks cottages and the keeper's office with its level gauges
- The angling club and its boathouse
- The pumping station
- A dark pine plantation on the valley side
- The new chapel, built with stones taken from the old one

| Role | How play changes here |
| --- | --- |
| **Killer** | The water hides everything, for now. Disposal is easy early and dangerous later, because the falling waterline exposes old and new bodies alike. You race the drought: move remains deeper, or plant them in the old graveyard where they will pass as historical. The valve tower lets you raise or drop the level, flood a lane with someone in it, or wash a scene away. |
| **Detective** | Archaeology meets forensics. Each week of drought exposes new ground, and with it decades-old secrets tangled with fresh killings. Silt holds footprints and wheel ruts; the detective dates remains by silt layers and lake-bed growth, and reads the old village records to learn who was drowned out of their homes and who profited. |

#### Systemic hooks

- The water level is a world clock that only falls, unless storms or the valves intervene, and it opens new map areas as it drops
- Silt and mud capture every footprint
- Two eras of evidence: historic bones and new victims are easy to confuse
- Drought heat frays tempers through the needs system, and a hosepipe ban sets neighbours against each other
- Valve sabotage floods the low streets

#### Mood and art direction

Bleached grass, cracked mud, a spire standing out of flat water, heat shimmer by day and a thick mist off the reservoir at dawn. Palette: dust ochre, algae green, drowned grey stone. Sound: dripping masonry, the hum of the dam, and a church bell heard where there is no church.

### The Marlowe Winter Quarters

*Murder dressed as a stunt gone wrong.*

Suggested: Every winter a family circus parks its wagons, animals and grudges inside the empty textile mill of a dead mill town to rehearse next season's show. It is a closed world of debts, rivalries, rigging and old blood feuds, beside a town that never wanted them. The ringmaster's family owns the show; everyone else owes it something.

#### Key locations

- The mill floor turned practice ring, with rigging, trapezes and nets
- The wagon circle and the performers' caravans
- The menagerie and the big-cat cages
- The costume loft and the knife-thrower's board
- The cookhouse
- The millpond and the wheel race
- The town across the canal: its pub and its police house
- The boneyard of rotting old wagons

| Role | How play changes here |
| --- | --- |
| **Killer** | Kill in plain sight and call it an accident: fray a trapeze rope, loosen a rigging shackle, slacken the safety net, swap a prop knife for a real one. The big cats are a disposal route that leaves evidence (bones in the straw, a vet who notices). Costumes and greasepaint make disguise part of daily life. Performers keep rigid rehearsal hours and have wide-open nights. |
| **Detective** | The circus closes ranks against outsiders, and performers lie to protect the troupe. The detective earns trust through the family hierarchy, or plays an insider such as a new clown or the vet. Rigging forensics read rope fibres, cut versus frayed ends and load marks. The town's prejudice makes the circus the default suspect, so the real killer may be a local. |

#### Systemic hooks

- Two reputation tracks, troupe and town, that pull against each other
- A rehearsal calendar that builds to one preview night with the whole town in the stands
- Animals react to blood scent and fear, revealing or hiding what happened
- Rigging wear: every rope and shackle ages, and tampering leaves cut fibres
- Caravans move: the troupe can relocate a crime scene overnight

#### Mood and art direction

Faded gold leaf, sawdust, oil lamps and work lights in a cavernous mill, frost on caravan windows, peeling posters. Palette: tarnished gold, faded crimson velvet, soot black, canal green. Sound: a calliope practising the same phrase, big cats pacing, rigging creaking overhead.

### Lachance Parish

*Heat rots every alibi.*

Suggested: A stilt-house town on a fictional southern bayou at the start of hurricane season: crawfish boats, a funeral home run by the same family for generations, a sheriff who is somebody's cousin, and a swamp that gives nothing back. The heat rots everything fast, including alibis, and the storm on the forecast map may wipe the town off it.

#### Key locations

- The boardwalk main street on stilts
- The family funeral home and its embalming room
- The levee and the pumping station
- Cypress swamp channels and duck blinds
- The bait shop and the ice house
- The dance hall
- The above-ground cemetery with its tombs
- The sheriff's office
- A drowned sugar mill deep in the swamp

| Role | How play changes here |
| --- | --- |
| **Killer** | Move by airboat and flat-bottomed skiff. The swamp and its alligators handle disposal, and bite wounds can pass for an accident. The funeral home is the ultimate laundering machine: an embalmer identity can make a murder vanish into an open-casket funeral. The heat speeds decay and smears the time of death. |
| **Detective** | Heat and humidity scramble time-of-death markers, so insects become the clock. Kin networks are tight, and every witness is someone's relative; the sheriff's family ties block warrants until the state police arrive. Landfall can sweep a case away, or dredge it up. |

#### Systemic hooks

- A hurricane track in the director: evacuation empties the town and leaves only those who chose to stay
- Flood levels that change by the hour
- Decay speed tied to heat, read through an insect clock
- A kinship graph that weighs loyalty above truth
- Above-ground tombs that can be opened and resealed

#### Mood and art direction

Southern Gothic: hanging moss, green-black water, lantern-lit porches, heat haze, blistered paint. Palette: swamp green, rust, bone-white tombs, storm purple. Sound: cicadas, bullfrogs, a fiddle from the dance hall and the rising wind.

### Cinder Flats

*Nowhere to hide in daylight.*

Suggested: A dying desert crossroads on an old highway: a motor court with a hand-painted sign, a diner, a gas station, a drive-in cinema that still runs at weekends, and a dry salt lake with the ruins of a borax works. There is no fog to hide in and no shadow at noon. The county sheriff is far away, and everyone here came to the desert to be forgotten.

#### Key locations

- The motor court and its cracked pool
- The diner
- The gas station with the town's only camera
- The drive-in cinema and its projection booth
- The salt flat and the borax ruins
- Old mine shafts in the hills
- The trailer park
- The water tower
- The highway and its passing trucks

| Role | How play changes here |
| --- | --- |
| **Killer** | You can be seen from far away in daylight, so killing is a night craft, and the desert night is truly dark. The desert disposes slowly, but scavengers circle and give you away. Strangers passing on the highway are victims nobody misses, and witnesses who drive off before anyone asks them. Heat makes accidents easy: empty a hiker's water, or disable a car out on the flat. |
| **Detective** | Watch from a distance: binoculars, the water tower, the projection booth. Tyre tracks and footprints in the dust last until the wind rises. Circling birds mark where to look. Witnesses are transient: truckers and motel guests leave on a schedule, so take their statements before they check out. |

#### Systemic hooks

- Visibility flips: huge sight range by day, near-blindness at night
- Dust storms erase tracks and blind the whole town
- Scavenger birds signal where a body lies
- A transient population that churns daily through the motel register
- Heat as a need: water and shade become survival stats

#### Mood and art direction

Bleached sun, hard shadows, rust and chrome, the drive-in screen glowing pale at night under a sky full of stars. No neon: painted signs, bare bulbs and headlights only. Palette: bone white, rust orange, faded turquoise, ink-black night. Sound: wind, a flapping screen, distant trucks, coyotes.

### RMS Corvina

*The voyage ends at port, and so does the case.*

Suggested: A grand ocean liner on a winter crossing of the North Atlantic in the 1930s: a floating town split into strict class decks, with first-class suites, second-class lounges, crowded steerage and a below-decks city of stokers, stewards and cooks. There are no police aboard, only the master-at-arms and a captain who wants no scandal before port. When the ship docks, the case closes, one way or another.

#### Key locations

- The grand staircase and the first-class dining saloon
- The promenade deck and the lifeboats
- Steerage berths
- The engine rooms, stokehold and coal bunkers
- The cold store and the ship's hospital
- The wireless room
- The purser's office and its strongroom
- The cargo hold

| Role | How play changes here |
| --- | --- |
| **Killer** | The sea is one step from every deck: a body over the rail is gone, but someone is always on watch. The stokehold furnaces are a disposal route. Uniforms and clothes (a steward's jacket, first-class evening dress) are disguise keys that open whole decks. The crossing is a ticking clock: whatever you do must be done before landfall. |
| **Detective** | There is no lab. Work with the ship's doctor's instruments, the purser's passenger manifest and telegrams through the wireless room, whose replies arrive the next day. Class shapes testimony: first class will not talk to stewards, and stewards see everything. Port is a hard deadline. |

#### Systemic hooks

- A fixed horizon: the voyage has a set number of days and ends at port
- Class decks as access zones, opened by disguise
- Sea state: storms tilt the ship, empty the decks and make falls plausible
- Wireless telegrams as delayed evidence and as a rumour channel
- Lifeboat drills and musters as crowd events and headcounts that reveal who is missing
- A period setting with no phones: rumour travels through stewards and gossip at dinner

#### Mood and art direction

Art-deco brass and walnut above, steam and coal dust below, lamp-lit corridors that lean with the swell, black water at night. Palette: brass gold, mahogany, cold Atlantic grey, steerage soot. Sound: the throb of the engines, the ship's horn, a dance band muffled through the bulkheads.

## Game name: Hyde

> **Chosen title.** Hyde. Redhook is its first setting, so where a setting name is needed the full title reads Hyde: Redhook. The island chapter is Hyde: Blackwater Cove.

Mr Hyde comes from Robert Louis Stevenson's Strange Case of Dr Jekyll and Mr Hyde (1886): the monster beneath the respectable face, the split self. Hyde also sounds like hide, which is the killer's whole game and the detective's whole hunt. It is short and iconic, with two meanings in four letters.

### Considered alternatives (Suggested)

Suggested: these titles were considered before William chose Hyde and are kept here as alternatives; any of them could still name a scenario or a setting. They aim for evocative, literary and unsettling rather than gamer or sci-fi; most grow out of lines, places and folklore already in this document. Each was checked with a quick web search in December 2026 for an existing well-known game with the same title. The check is a quick search, not a trademark search.

| Title candidate | Why it fits | Quick web check (December 2026) |
| --- | --- | --- |
| **Stiletto (runner-up)** | A slim assassin's dagger and a high heel. | No released game with this title found. An unreleased Xbox 360 Kinect game called Stiletto was in development from 2010 to 2013. |
| **Kill Your Darlings (previous working title)** | The previous working title: the writing advice to cut what you love (originally murder your darlings, from Arthur Quiller-Couch), made literal. | A 2013 film shares the title, which does not matter for a non-commercial personal gift. |
| **The Drowned Peal** | From the folklore of the bell rung for the drowned miners: a sound that tells you someone is dead. | No game with this title found. A small free browser game is called The Drowned Bell (close, but different). |
| **The Island Keeps a Ledger** | From the vicar's line; the whole game is a record of who did what, and it never forgets. | No game with this title found. |
| **What the Tide Keeps** | Bodies go out with the tide and come back; secrets do the same. | No game found, but two 2026 novels use this title, and a viral 2026 browser game is called What the Water Keeps. |
| **Fourteen Bells** | The bell rung fourteen times for the Mercy Disaster; a count that keeps growing. | No game with this title found. A small itch.io platformer mentions fourteen bells in its description. |
| **Mercy Tide** | Wheal Mercy and the tide clock in one phrase; mercy is the one thing the island lacks. | No game with this title found, but the horror fishing game Mourning Tide (Steam, December 2026) sounds very close. |
| **Every Room Has a Number** | Hester's line about the sealed Room 9: polite on the surface, a threat underneath. | No game with this title found. Generic escape-room games called Room with Number exist. |
| **Forty Minutes Dark** | The forty minutes the keeper let the light go out: one choice that hides everything after it. | No game with this title found. |
| **Nothing Bad Ever Happens Here** | Eliot's careless boast, and the lie the whole town tells itself. | No game found, but at least two 2026 novels use this title. |
| **Lantern Hours** | The festival nights and the hours after dark when the lanterns come out. | Near clash: an iOS puzzle game is called Lantern Hour: Cozy Houses. |
| **Quiet Hands** | What the killer needs and what the detective looks for; soft, and wrong. | Clash: a small indie game in development is called Quiet Hands. |

---

*Converted from [hyde-gdd.docx](source/hyde-gdd.docx). Original review comment on `[SISTER]` placeholder: replace `[SISTER]` across the Personal touches section once confirmed.*
