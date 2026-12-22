// Machinations. Each leg runs from one landing to the next. The initial gives the
// compass direction. The rest are crossings, in order. Positions in tile units.
// p shove, b double shove, h hammer, m mill, x press, j staggered stepping stones
// g gear, G opposing gear, k small gears, f fan, s swinging deck, d/D short/long
// rolling candy, r roof, t turret, l lift. Minus marks a descent. Adjoining platforms in a chain
// can share one jump instead of a break on a catwalk.
namespace {
struct Course { const char *name, *legs; };

constexpr Course kCourses[5][4] = {
    { // The rooftops teach the snow mark, then the first linked machines.
        {"First Shift",    "Npr Egd Nhs Wrf Npj Etg Ndm"},
        {"Snow Caps",      "Nrj Wpt Ndr Egf Erh Nst Wdg"},
        {"Side Effects",   "Nbp Esh SbD Erg Nmp Eft Ndx"},
        {"Closing Time",   "Nrg Nps Wdh Sft Wbm NgD Ejs Ngt"}
    },
    { // Switchbacks between clock faces. Pairs of small gears run along x.
        {"Minute Hand",    "Ngd Ekp Nrt Wkh Nsf Egb NdG Etj"},
        {"Against Time",   "Npr WkG Sfd Wbt Ngh NDs Ekr Nfm"},
        {"Split Seconds",  "Nsr Egk Nhd Wtf NGb EkD Nxs Wgj"},
        {"The Escapement", "Ngr Wsk Ndb Etk Efh N-Gd Wkm Ngs Etp"}
    },
    { // A suspended confectionery. Change roller width and direction mid-run.
        {"Ribbon Candy",   "NdD Epf Ndh WDt Ngs Erb Ndj Wfm"},
        {"Peppermint",     "Nfr Wdd Shs Wgp NDf Wbt Sdj Wmx"},
        {"Sugar Rush",     "Nbd Nfs EdD Smr Etg Ndh Ejf NDp"},
        {"Twist and Turn", "Ndg Wft NDs Ebj Edr N-fh WdD Ngp Ets"}
    },
    { // Counter-swinging decks and shafts, alternating climbs and drops.
        {"The Bell Rope",  "Nhs Etr Nlp Wsf Ndh Esg Ntx Ebr"},
        {"High Wire",      "Nsd Wbh Nft Esl NGj Wsh Ndr Wpf"},
        {"Pendulum Row",   "Nss Ehd Sft Esb Nlg Ems SDr Egh"},
        {"Six Bells",      "Nsh Wft NDb Esk Esr Nlh Wgs Ndf Ebt"}
    },
    { // Long combinations before the next safe landing.
        {"Roof Run",       "Nrpt Egd Nfs Wtrh Nbl EdG Nms Wtj"},
        {"Overdrive",      "Ngf Wdbs Sht Wkg NlD Wsf Nbr Wmxg"},
        {"Dead Centre",    "Nsgd Ekr Nbx Wfh Ntrg Eds N-Dm Wks Npt"},
        {"Midnight",       "Nprt WkD Nshf Egd Ebt NlG Wfds Nbx Ekg Ntrh"}
    }
};

// Expand to the normal text format so versioning, editor reports and the game
// all consume exactly the same plan. No run-time random draws or extra assets.
// v93: a leg of 21 tiles (63 m) and more gets a checkpoint of its own on a landing, with 8 tiles at least on each side.
constexpr float kLongLeg = 21.f, kLegPart = 8.f;
float Tiles(char kind) {   // about how far a crossing and its landing take the way (see the steps below)
    switch (kind) {
    case 'p': case 'h': case 'm': case 'x': return 5.f;
    case 'b': return 8.f;
    case 'r': case 't': return 6.3f;
    case 'g': case 'G': return 7.9f;
    case 'k': return 10.8f;
    case 's': return 6.8f;
    case 'f': return 8.9f;
    case 'd': return 9.3f;
    case 'D': return 10.5f;
    case 'j': return 10.6f;
    case 'l': return 10.8f;
    default: return 0.f;
    }
}

std::string Machinations(int chapter) {
    std::ostringstream out;
    out.imbue(std::locale::classic());
    const char* looks[] = { "roofs", "works", "yard", "ridge", "works" };
    for (int stage = 0; stage < 4; ++stage) {
        const auto& course = kCourses[chapter - 1][stage];
        const int seed = chapter * 100 + stage + 1;
        out << "level " << 601 + stage << " like " << seed << " time " << 630 + 45 * chapter + stage * 30
            << " face 0 name " << course.name << "\nopen\nlook " << looks[chapter - 1] << "\nlamps 0.32\n";
        float x = 0, z = 0, y = 6;
        int dx = 0, dz = 1, turn = 0, swings = 0, roofs = 0;
        float sinceSave = 0;   // v93: tiles since the last checkpoint; a long leg gets one on a landing too (70 m at most)
        const auto step = [&](float n) { x += dx * n; z += dz * n; sinceSave += std::fabs(n); };
        const auto at = [&](float ahead = 0, float side = 0) {
            out << ' ' << x + ahead * dx + side * dz << ' ' << z + ahead * dz - side * dx;
        };
        const auto pad = [&] {
            out << "look " << looks[chapter - 1] << "\nbase stone\nfloor " << x - 1 << ' ' << z - 1 << " 3 3 " << y << " d8\n";
        };
        const auto walk = [&](int n) {
            out << "look bare\nbase iron\nroad " << y;
            at(); step(float(n - 1)); at(); out << '\n';
        };
        pad();
        // v97: every second landing is a yard to fight in, 5 by 4 tiles, before the corner with the checkpoint; the last one
        // guards the exit. On the other legs a raven crosses the walkway after the last machine.
        const auto yard = [&](int number) {
            static constexpr const char* kCrews[5][3] = { { "Wintertroll", "Hedgehog", "Yeti_Little" }, { "Wintertroll", "Penguin_Walk_Only", "Yeti_Little" },
                { "Yeti_Little", "Hedgehog", "PolarBear" }, { "PolarBear", "Wintertroll", "Yeti_Little" }, { "PolarBear_Quick", "Wintertroll", "PolarBear" } };
            const float x0 = std::min(x + dx * 1 - 2 * std::abs(dz), x + dx * 4 - 2 * std::abs(dz)), z0 = std::min(z + dz * 1 - 2 * std::abs(dx), z + dz * 4 - 2 * std::abs(dx));
            out << "look " << looks[chapter - 1] << "\nbase stone\nfloor " << x0 << ' ' << z0 << (dx ? " 4 5 " : " 5 4 ") << y << " d8\n";
            const auto beat = [&](int who, float a, float s, float a2, float s2) {
                out << "walk " << kCrews[chapter - 1][(who + number) % 3]; at(a, s); out << ' ' << y << ' '; at(a2, s2); out << ' ' << y << '\n';
            };
            beat(0, 2, -1, 2, 1);
            beat(1, 3, 1, 3, -1);
            if (chapter > 1 || number > 1) beat(2, 1.5f, 2, 3.5f, 2);
            if (chapter > 2) beat(0, 3.5f, -2, 1.5f, -2);
        };
        std::istringstream count(course.legs);
        int yards = 0;
        std::string ways;   // where each leg goes
        for (std::string leg; count >> leg;) ways += char(std::tolower(leg[0]));
        const int legs = int(ways.size());
        bool fought = false;   // a yard before this corner: its checkpoint stands where the next way begins, so nobody cuts past it
        std::istringstream route(course.legs);
        for (std::string leg; route >> leg;) {
            dx = (leg[0] == 'E') - (leg[0] == 'W');
            dz = (leg[0] == 'N') - (leg[0] == 'S');
            const char axis = dz ? 'n' : 'e', cross = dz ? 'e' : 'n';
            const char dir = char(std::tolower(leg[0]));
            if (turn) {
                out << "save"; at(fought ? 2.f : 0.f); out << ' ' << y << "\nsign " << dir; at(fought ? 1.f : 0.f, -1); out << ' ' << y << '\n';
            }
            sinceSave = 0;
            ++turn;
            const bool fight = turn % 2 == 0 || turn == legs;
            fought = fight;
            step(2);
            walk(2);
            const int grade = leg[1] == '-' ? -1 : 1;
            for (size_t index = 1; index < leg.size(); ++index) {
                const char kind = leg[index];
                if (kind == '-') continue;
                // Only one tile wide through a gate. Leave a full tile to wait on both sides.
                if (kind == 'p' || kind == 'b' || kind == 'h' || kind == 'm' || kind == 'x') {
                    step(1);
                    walk(kind == 'b' ? 7 : 4);
                    if (kind == 'b') {
                        out << "push " << cross; at(-5); out << ' ' << y << " clear\n";
                    }
                    if (kind == 'h') out << "hammer " << axis;
                    else if (kind == 'm') out << "mill " << axis;
                    else if (kind == 'x') out << "stamp";
                    else out << "push " << cross;
                    at(-2); out << ' ' << y << " clear\n";
                    continue;
                }
                const float rise = grade * (0.45f + 0.08f * chapter);
                y += rise;
                float exit = 0;
                if (kind == 'r' || kind == 't') {
                    step(2.15f);
                    out << "roof " << (kind == 't' ? "tower" : "house"); at();
                    out << ' ' << y << ' ' << (roofs++ + stage) % 4 << "\nb"; at(); out << '\n';
                    exit = 2.15f;
                } else if (kind == 'g' || kind == 'G' || kind == 'k') {
                    const bool small = kind == 'k';
                    const bool left = (dx > 0 || dz < 0) != (kind == 'G');
                    step(small ? 2.45f : 2.95f);
                    for (int wheel = 0; wheel < (small ? 2 : 1); ++wheel) {
                        if (wheel) step(2.95f);
                        out << "cog " << axis << (small ? " S " : " L ") << (left != (wheel != 0) ? 'L' : 'R');
                        at(); out << ' ' << y - (small ? 3.9f : 7.7f) << "\na"; at(); out << '\n';
                    }
                    exit = small ? 2.45f : 2.95f;
                } else if (kind == 's') {
                    // Across the narrow axis, so the deck sweeps sideways through the gap.
                    step(2.4f);
                    out << "swing " << cross << ' ' << 1 + (swings++ % 2); at(); out << ' ' << y - 0.4f << " clear\nb"; at(); out << '\n';
                    exit = 2.4f;
                } else if (kind == 'f') {
                    step(3.45f);
                    out << "fan"; at(); out << ' ' << y << "\na"; at(); out << '\n';
                    exit = 3.45f;
                } else if (kind == 'd' || kind == 'D') {
                    const bool wide = kind == 'D';
                    exit = wide ? 4.25f : 3.65f;
                    step(exit);
                    out << "drum " << axis << (wide ? " XL" : " M"); at(); out << ' ' << y << "\nrow a";
                    at(-1); out << ' ' << y; at(1); out << ' ' << y << " 3\n";
                } else if (kind == 'j') {
                    out << "hop stone d3";
                    for (int hop = 0; hop < 3; ++hop) {
                        step(2.15f); at(0, (hop == 1 ? -0.72f : 0.72f)); out << ' ' << y;
                        y += rise;
                    }
                    out << '\n';
                    exit = 2.15f;
                } else if (kind == 'l') {
                    step(2.4f);
                    out << "lift S"; at(); out << ' ' << y;
                    step(4); y += 5.f;
                    at(); out << ' ' << y << '\n';
                    exit = 2.4f;
                } else return {};
                // Alternate safe pauses with direct transfers. Remove both half-tiles plus
                // one tile of jump distance. Keep the full takeoff for gears and lifts.
                const bool link = chapter >= 2 && index + 1 < leg.size()
                    && std::strchr("rtsfdD", kind) && std::strchr("rtsfdD", leg[index + 1])
                    && !(std::strchr("rt", kind) && std::strchr("rt", leg[index + 1]));
                if (link) step(exit - 2.f);
                else {
                    step(exit);
                    float ahead = fight ? 6.f : 2.f;   // tiles still to go in this leg, about
                    for (size_t k = index + 1; k < leg.size(); ++k) ahead += Tiles(leg[k]);
                    if (sinceSave >= kLegPart && ahead >= (fight ? 6.f : kLegPart) && sinceSave + ahead >= kLongLeg) {   // the landing after a crossing: safe to wait on
                        out << "save"; at(); out << ' ' << y << '\n';
                        sinceSave = 0;
                    }
                    walk(index + 1 == leg.size() ? 2 : 3);
                }
            }
            if (fight) {
                yard(++yards);
                if (turn < legs) { out << "sign " << ways[size_t(turn)]; at(4, -1); out << ' ' << y << '\n'; }
                step(4);
            }
            else if (chapter > 1 || turn > 1) {
                out << "line Raven_Elevator"; at(-0.5f, -2.5f); out << ' ' << y + 1.3f << ' '; at(-0.5f, 2.5f); out << ' ' << y + 1.3f << '\n';
            }
            step(2);
            pad();
        }
        out << "exit"; at(); out << ' ' << y << "\nfill\nwoods " << seed + 800
            << " 80 34 -5 hills 12\n";
    }
    return out.str();
}
} // namespace
