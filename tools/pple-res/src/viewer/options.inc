// Menu de opcoes do jogo do bolo e partida salva. Incluido no fim de overlays.cpp.

std::string App::options_path(const char* name) const {
    char* base = SDL_GetPrefPath("pple", "purbleplace");
    if (base == nullptr) return {};
    const std::string path = std::string(base) + name;
    SDL_free(base);
    return path;
}

// Controles de RT_DIALOG (DLGTEMPLATE e DLGTEMPLATEEX). Controles sem ID (-1) entram como
// 100000 + posicao no dialogo.
void App::load_mui_dialogs(const PeImage& pe) {
    for (const auto& entry : pe.resources()) {
        if (entry.type != "#5" || entry.name.size() < 2 || entry.name[0] != '#') continue;
        const int dialog = std::atoi(entry.name.c_str() + 1);
        const auto b = pe.read(entry);
        std::size_t p = 0;
        const auto u16 = [&](std::size_t at) -> std::uint32_t {
            return at + 2 <= b.size() ? b[at] | (b[at + 1] << 8) : 0u;
        };
        const auto u32 = [&](std::size_t at) { return u16(at) | (u16(at + 2) << 16); };
        const auto field = [&]() {  // texto, ou ordinal quando comeca com 0xFFFF
            std::u16string text;
            if (u16(p) == 0xFFFF) { p += 4; return text; }
            while (p + 2 <= b.size() && u16(p) != 0) { text.push_back(static_cast<char16_t>(u16(p))); p += 2; }
            p += 2;
            return text;
        };
        const bool ex = u16(2) == 0xFFFF;
        const std::uint32_t style = u32(ex ? 12 : 0), count = u16(ex ? 16 : 8);
        p = ex ? 26 : 18;
        field();  // menu
        field();  // classe
        mui_dialogs[{dialog, 0}] = pple::utf8_from_utf16(field());  // titulo
        if (style & 0x40) { p += ex ? 6 : 2; field(); }         // fonte
        for (std::uint32_t c = 0; c < count && p < b.size(); ++c) {
            p = (p + 3) & ~std::size_t{3};
            std::uint32_t id = ex ? u32(p + 20) : u16(p + 16);
            p += ex ? 24 : 18;
            field();  // classe do controle
            const std::u16string text = field();
            p += 2 + u16(p);
            if (id == 0xFFFFFFFFu || id == 0xFFFFu) id = 100000 + c;
            mui_dialogs[{dialog, id}] = pple::utf8_from_utf16(text);
        }
    }
}

// Texto do dialogo sem o '&' de atalho; o ingles do proprio jogo quando nao ha .mui.
std::string App::dialog_text(int dialog, std::uint32_t id, const char* english) const {
    const auto it = mui_dialogs.find({dialog, id});
    std::string s = it == mui_dialogs.end() || it->second.empty() ? english : it->second;
    s.erase(std::remove(s.begin(), s.end(), '&'), s.end());
    return s;
}

void App::options_load() {
    std::size_t size = 0;
    void* data = SDL_LoadFile(options_path("opcoes.txt").c_str(), &size);
    if (data == nullptr) return;  // primeira vez: padroes
    std::istringstream in(std::string(static_cast<char*>(data), size));
    SDL_free(data);
    int sound = 1, tips = 1, one = 0, keep = 0;
    if (!(in >> sound >> tips >> one >> keep)) return;
    opt_sound = sound != 0;
    opt_tips = tips != 0;
    opt_one_cake = one != 0;
    opt_continue = keep != 0;
    mute = !opt_sound;
    tips_enabled = opt_tips;
}

void App::options_store() {
    std::ostringstream out;
    out << opt_sound << ' ' << opt_tips << ' ' << opt_one_cake << ' ' << opt_continue;
    const std::string text = out.str();
    SDL_SaveFile(options_path("opcoes.txt").c_str(), text.data(), text.size());
}

bool App::options_visible() const {
    if (screen == Screen::ComfyCakes) return cakes_ready && !result_shown;
    return screen == Screen::Difficulty && picker_cakes;
}

// Refaz os desenhos so quando algo muda, para nao recriar texturas de texto a cada quadro.
// A organizacao segue o dialogo 169 (opcoes do Comfy Cakes) e o 239 (partida em andamento).
void App::options_update() {
    if (!options_visible()) options_open = options_confirm = false;
    std::string key = !options_visible() ? "" : "g";
    if (options_open) {
        key = "o" + std::to_string(opt_difficulty) + std::to_string(edit_one_cake) +
              std::to_string(edit_sound) + std::to_string(edit_tips) + std::to_string(edit_continue) +
              std::to_string(options_confirm);
    }
    if (key == options_key) return;
    options_key = key;
    free_direct(options_draws);
    options_buttons.clear();
    if (key.empty()) return;
    load_tip_styles();
    const auto add = [&](const char* id, float x, float y, float w, float h, const std::string& text) {
        UiButton b;
        b.id = id;
        b.rect = SDL_FRect{x, y, w, h};
        const std::size_t cut = text.find('\n');
        b.label = text.substr(0, cut);
        if (cut != std::string::npos) {
            const std::size_t from = text.find_first_not_of(' ', cut + 1);
            if (from != std::string::npos) b.detail = text.substr(from);
        }
        options_buttons.push_back(b);
    };
    const auto words = [&](const std::string& text, float y, float size) {
        append_text(options_draws, green_style().title_face, size, green_style().title_colour, text,
                    216.0f, y, 368.0f);
    };
    if (!options_open) {
        add("open", 358.0f, 4.0f, 84.0f, 30.0f, dialog_text(169, 0, "Options"));
    } else if (options_confirm) {
        append_panel(options_draws, 200.0f, 90.0f, 400.0f, 320.0f);
        words(dialog_text(239, 1185, "Change Game Settings"), 104.0f, 14.0f);
        words(dialog_text(239, 100000, "These settings won't apply to the game in progress. "
                                       "What do you want to do?"), 138.0f, 10.0f);
        add("new", 220.0f, 196.0f, 360.0f, 40.0f, dialog_text(239, 1, "Quit and Start a &New Game"));
        words(dialog_text(239, 100002, "Start a new game with the new settings. This counts as a "
                                       "loss in your statistics."), 240.0f, 8.0f);
        add("finish", 220.0f, 290.0f, 360.0f, 40.0f, dialog_text(239, 2, "&Finish the Game"));
        words(dialog_text(239, 100004, "The new settings apply to your next game."), 334.0f, 8.0f);
    } else {
        const auto radio = [&](int level, std::uint32_t id, const char* english) {
            static const char* ids[] = {"level0", "level1", "level2"};
            add(ids[level], 216.0f, 62.0f + level * 46.0f, 368.0f, 44.0f,
                std::string(opt_difficulty == level ? "(•) " : "( ) ") + dialog_text(169, id, english));
        };
        const auto check = [&](const char* name, float y, bool on, std::uint32_t id, const char* english) {
            add(name, 216.0f, y, 368.0f, 44.0f, std::string(on ? "[x] " : "[  ] ") + dialog_text(169, id, english));
        };
        append_panel(options_draws, 200.0f, 8.0f, 400.0f, 480.0f);
        words(dialog_text(169, 0, "Options"), 18.0f, 14.0f);
        words(dialog_text(169, 1011, "Set Comfy Cakes Difficulty"), 44.0f, 10.0f);
        radio(0, 1006, "&Beginner\n Easy recipes, one cake at a time");
        radio(1, 1007, "&Intermediate\n Harder recipes, multiple cakes ");
        radio(2, 1008, "Ad&vanced\n Hardest recipes, multiple cakes");
        check("one", 200.0f, edit_one_cake, 1010, "&One cake at a time in Intermediate, Advanced");
        words(dialog_text(169, 100011, "Set Game Options"), 250.0f, 10.0f);
        check("sound", 268.0f, edit_sound, 1016, "&Play sounds");
        check("tips", 314.0f, edit_tips, 1015, "&Show tips");
        check("keep", 360.0f, edit_continue, 1020, "Always continue saved &game");
        add("ok", 240.0f, 426.0f, 150.0f, 44.0f, dialog_text(169, 1, "OK"));
        add("cancel", 410.0f, 426.0f, 150.0f, 44.0f, dialog_text(169, 2, "Cancel"));
    }
    for (const UiButton& b : options_buttons) append_button(options_draws, b, 10.0f);
}

bool App::options_click(float sx, float sy, bool motion_only) {
    if (!options_visible()) return false;
    const UiButton* hit = nullptr;
    for (const UiButton& b : options_buttons)
        if (sx >= b.rect.x && sx < b.rect.x + b.rect.w && sy >= b.rect.y && sy < b.rect.y + b.rect.h)
            hit = &b;
    // Com o painel aberto, nada passa para o jogo atras dele.
    if (motion_only || hit == nullptr) return options_open;
    const std::string id = hit->id;
    const bool in_room = screen == Screen::ComfyCakes;
    const int current = in_room ? (next_difficulty >= 0 ? next_difficulty : cakes_difficulty) : 0;
    if (id == "open") {
        options_open = true;
        options_confirm = false;
        opt_difficulty = current;
        edit_one_cake = opt_one_cake;
        edit_sound = opt_sound;
        edit_tips = opt_tips;
        edit_continue = opt_continue;
    } else if (id == "level0" || id == "level1" || id == "level2") {
        opt_difficulty = id.back() - '0';
    } else if (id == "one") {
        edit_one_cake = !edit_one_cake;
    } else if (id == "sound") {
        edit_sound = !edit_sound;
    } else if (id == "tips") {
        edit_tips = !edit_tips;
    } else if (id == "keep") {
        edit_continue = !edit_continue;
    } else if (id == "cancel") {
        options_open = false;
    } else if (id == "new") {
        options_open = options_confirm = false;
        cake_record(false, 0);  // abandonar conta como derrota, como o aviso diz
        start_cakes(opt_difficulty);
    } else if (id == "finish") {
        options_open = options_confirm = false;
        next_difficulty = opt_difficulty;
    } else if (id == "ok") {
        const bool one_changed = edit_one_cake != opt_one_cake;
        const bool level_changed = opt_difficulty != current;
        opt_one_cake = edit_one_cake;
        opt_sound = edit_sound;
        opt_tips = edit_tips;
        opt_continue = edit_continue;
        options_store();
        mute = !opt_sound;
        initialise_cake_audio(bundle, mute);
        tips_enabled = opt_tips;
        if (mute) stop_all_sfx();
        if (!tips_enabled) {
            hide_tip();
            if (in_room) {
                cakes_chef_show(0, "");  // tira o Chef que ja estiver em cena
                cakes_redraw();
            }
        }
        const bool needs_new = level_changed || (one_changed && in_room && cakes_difficulty != 0);
        if (needs_new && in_room && !cakes_over && cakes_moves > 0) {
            options_confirm = true;  // partida em andamento: pergunta como o jogo
        } else {
            options_open = false;
            if (needs_new) start_cakes(opt_difficulty);
        }
    }
    return true;
}

namespace {
void write_cake(std::ostream& out, const pple::Cake& c) {
    out << c.shape << ' ' << c.height_delta << ' ' << c.layers.size();
    for (const auto& l : c.layers)
        out << ' ' << l.station << ' ' << l.index << ' ' << l.shape << ' ' << l.glaze_icing << ' '
            << l.orientation;
    out << '\n';
}
bool read_cake(std::istream& in, pple::Cake& c) {
    std::size_t n = 0;
    if (!(in >> c.shape >> c.height_delta >> n) || n > 64) return false;
    c.layers.resize(n);
    for (auto& l : c.layers)
        in >> l.station >> l.index >> l.shape >> l.glaze_icing >> l.orientation;
    return static_cast<bool>(in);
}
}  // namespace

// Grava quando a tela esta parada (sem animacao) e algo mudou; apaga quando a partida acaba.
void App::cakes_autosave() {
    if (screen != Screen::ComfyCakes || !cakes_ready) return;
    if (cakes_over) {
        if (cakes_saved != "-") SDL_RemovePath(options_path("bolo.sav").c_str());
        cakes_saved = "-";
        return;
    }
    if (cakes_tool_busy || cakes_transport.belt_time >= 0 || cakes_transport.inlet_time >= 0 ||
        cakes_transport.shipping_time >= 0 || !cakes_transport.shipping_pending.empty() ||
        cakes_transport.judge_after_slide)
        return;
    std::ostringstream out;
    out << 2 << ' ' << cakes_one_cake_at_a_time << ' ' << cakes_difficulty << ' ' << cakes_single_cake << ' ' << cakes_current_slot << ' '
        << cakes_correct << ' ' << cakes_missed << ' ' << cakes_moves << ' ' << cakes_slides << ' '
        << cakes_score << ' ' << cakes_minimum_moves << ' ' << cakes_paper_to_pan_slides << ' '
        << cakes_matched_seen << ' ' << cakes_clock.slides << ' ' << cakes_clock.started << ' '
        << cakes_clock.entry_clear << '\n';
    for (int type : cakes_machine_type) out << type << ' ';
    out << '\n';
    write_cake(out, cakes_target);
    out << cakes_belt.size() << '\n';
    for (std::size_t p = 0; p < cakes_belt.size(); ++p) {
        out << cakes_belt_present[p] << ' ' << cakes_belt[p].station << ' '
            << cakes_transport.positions[p].first << ' ' << cakes_transport.positions[p].second << ' ';
        write_cake(out, cakes_belt[p]);
    }
    const std::string text = out.str();
    if (text == cakes_saved) return;
    if (SDL_SaveFile(options_path("bolo.sav").c_str(), text.data(), text.size())) cakes_saved = text;
}

bool App::cakes_resume() {
    std::size_t size = 0;
    void* data = SDL_LoadFile(options_path("bolo.sav").c_str(), &size);
    if (data == nullptr) return false;
    std::istringstream in(std::string(static_cast<char*>(data), size));
    SDL_free(data);
    int version = 0, level = 0, single = 0, slot = 0, correct = 0, missed = 0, moves = 0, slides = 0,
        score = 0, minimum = 0, paper = 0, seen = 0, one = 0, clock_slides = 0, started = 0, clear = 0;
    in >> version >> one >> level >> single >> slot >> correct >> missed >> moves >> slides >> score >>
        minimum >> paper >> seen >> clock_slides >> started >> clear;
    int types[6] = {};
    for (int& type : types) in >> type;
    pple::Cake target;
    std::size_t count = 0;
    if (!in || version != 2 || level < 0 || level > 2 || !read_cake(in, target) || !(in >> count) ||
        count != static_cast<std::size_t>(pple::kCakeBeltSlots) || slot < 0 ||
        slot >= static_cast<int>(count))
        return false;
    std::vector<pple::Cake> belt(count);
    std::vector<bool> present(count);
    std::vector<std::pair<float, float>> positions(count);
    for (std::size_t p = 0; p < count; ++p) {
        int here = 0, station = 0;
        in >> here >> station >> positions[p].first >> positions[p].second;
        if (!read_cake(in, belt[p])) return false;
        belt[p].station = station;
        present[p] = here != 0;
    }
    start_cakes(level);  // carrega recursos e a sala; depois o estado salvo entra por cima
    if (!cakes_ready) return false;
    cakes_single_cake = single != 0;
    cakes_one_cake_at_a_time = one != 0;
    cakes_current_slot = slot;
    cakes_correct = correct;
    cakes_missed = missed;
    cakes_moves = moves;
    cakes_slides = slides;
    cakes_score = score;
    cakes_minimum_moves = minimum;
    cakes_paper_to_pan_slides = paper;
    cakes_matched_seen = seen != 0;
    cakes_clock = {};
    cakes_clock.slides = clock_slides;
    cakes_clock.started = started != 0;
    cakes_clock.entry_clear = clear != 0;
    for (std::size_t i = 0; i < 6; ++i) cakes_machine_type[i] = types[i];
    cakes_target = target;
    cakes_belt = belt;
    cakes_belt_present = present;
    cakes_transport.positions = positions;
    cakes_refresh();
    return true;
}

// Uma linha por dificuldade: jogadas, vitorias, bolos errados, recorde e data do recorde.
void App::cake_record(bool won, int score) {
    CakeStats all[3];
    std::size_t size = 0;
    if (void* data = SDL_LoadFile(options_path("estatisticas.txt").c_str(), &size)) {
        std::istringstream in(std::string(static_cast<char*>(data), size));
        SDL_free(data);
        for (CakeStats& s : all) in >> s.played >> s.won >> s.wrong >> s.high >> s.date;
    }
    CakeStats& s = all[std::clamp(cakes_difficulty, 0, 2)];
    ++s.played;
    if (won) ++s.won;
    s.wrong += cakes_missed;
    if (won && score > s.high) {
        s.high = score;
        SDL_Time now = 0;
        SDL_DateTime date{};
        if (SDL_GetCurrentTime(&now) && SDL_TimeToDateTime(now, &date, true))
            s.date = std::to_string(date.day) + "/" + std::to_string(date.month) + "/" +
                     std::to_string(date.year);
    }
    cake_stats = s;
    std::ostringstream out;
    for (const CakeStats& each : all)
        out << each.played << ' ' << each.won << ' ' << each.wrong << ' ' << each.high << ' '
            << each.date << '\n';
    const std::string text = out.str();
    SDL_SaveFile(options_path("estatisticas.txt").c_str(), text.data(), text.size());
}

void App::draw_cake_result() {
    const bool won = result_won;
    const int dialog = won ? 115 : 113;
    append_panel(result_draws, 200.0f, 16.0f, 400.0f, 464.0f);
    const auto put = [&](const std::string& text, float x, float y, float size, bool strong) {
        append_text(result_draws, green_style().body_face, size,
                    strong ? green_style().title_colour : 0x00303030u, text, x, y, 0.0f);
    };
    const auto width = [&](const std::string& text, float size) {
        int w = 0, h = 0;
        measure_text(green_style().body_face, size, text, 0.0f, w, h);
        return static_cast<float>(w);
    };
    const auto centre = [&](const std::string& text, float y, float size) {
        put(text, 400.0f - width(text, size) * 0.5f, y, size, true);
    };
    // O texto do dialogo traz um valor de exemplo depois dos dois-pontos.
    const auto label = [&](std::uint32_t id, const char* english) {
        const std::string s = dialog_text(dialog, id, english);
        const std::size_t colon = s.find(':');
        return colon == std::string::npos ? s : s.substr(0, colon + 1);
    };
    const auto row = [&](std::uint32_t id, const char* english, int value, float y) {
        put(label(id, english), 232.0f, y, 10.0f, false);
        const std::string v = std::to_string(value);
        put(v, 568.0f - width(v, 10.0f), y, 10.0f, false);
    };
    centre(dialog_text(dialog, 0, won ? "Game Won" : "Game Lost"), 28.0f, 11.0f);
    centre(won ? dialog_text(115, 1132, "Congratulations, you won the game! ")
               : dialog_text(113, 100003, "Sorry, you lost this game. Better luck next time! "),
           56.0f, 12.0f);
    const int average = cake_stats.played > 0 ? cake_stats.wrong / cake_stats.played : 0;
    const int percent = cake_stats.played > 0 ? cake_stats.won * 100 / cake_stats.played : 0;
    float y = 120.0f;
    if (won) {
        // Tabelas do PurblePlace.exe (dialogo de fim do Comfy Cakes, 0x100065B42): o nivel e o
        // ultimo cuja pontuacao minima a pontuacao final alcanca.
        static const int table[3][5] = {{0, 130, 400, 1250, 1600},
                                        {0, 150, 500, 1500, 2000},
                                        {0, 200, 400, 2000, 3000}};
        const int* minimum = table[std::clamp(cakes_difficulty, 0, 2)];
        int rank = 1;
        while (rank < 5 && cakes_final >= minimum[rank]) ++rank;
        static const int ids[] = {170, 187, 188, 189, 190};
        static const char* names[] = {"Rank: Kitchen Trainee", "Rank: Apprentice Baker", "Rank: Baker",
                                      "Rank: Baker Supreme", "Rank: Master Chef"};
        const std::string text = mui_text(ids[rank - 1]);
        centre(text.empty() ? names[rank - 1] : text, 150.0f, 13.0f);
        // Ranking stars: Comfy Cakes chef from the EXE PNG resources.
        // #181 = Chef (blue, hat); #227 = Professor from Purble Pairs (wrong character).
        if (SDL_Texture* chef = load_exe_png("#181")) {  // 109x178 chef; half-size stars
            const float w = 55.0f, h = 90.0f;
            const float first = 400.0f - (rank * w + (rank - 1) * 6.0f) * 0.5f;
            for (int i = 0; i < rank; ++i) {
                DrawItem d;
                d.texture = chef;
                d.src = SDL_FRect{0.0f, 0.0f, 109.0f, 178.0f};
                d.dst = SDL_FRect{first + i * (w + 6.0f), 66.0f, w, h};
                d.alpha = 255;
                result_draws.push_back(d);
            }
        }
        const auto& vars = cakes_model.vars(cakes_difficulty);
        append_panel(result_draws, 216.0f, 170.0f, 368.0f, 160.0f);
        put(dialog_text(115, 1055, "Game Score"), 232.0f, 178.0f, 10.0f, true);
        row(1093, "Correct Cakes Made:", cakes_correct, 200.0f);
        row(1094, "Correct Cakes Score:", cakes_correct * vars.right_cake_points, 218.0f);
        row(1095, "Incorrect Cakes Made:", cakes_missed, 236.0f);
        row(1096, "Incorrect Cakes Penalty:", cakes_missed * vars.wrong_cake_points, 254.0f);
        row(1083, "Efficiency Bonus:", cakes_bonus, 272.0f);
        put(label(1098, "Final Score:") + " " + std::to_string(cakes_final), 232.0f, 298.0f, 13.0f, true);
        y = 342.0f;
    }
    const std::string high = std::to_string(cake_stats.high);
    put(label(won ? 1089 : 1082, "High Score:") + " " + high, 224.0f, y, 10.0f, false);
    put(label(won ? 1090 : 1083, "Average number of incorrect cakes:") + " " + std::to_string(average),
        224.0f, y + 20.0f, 10.0f, false);
    put(label(won ? 1088 : 1081, "Games played:") + " " + std::to_string(cake_stats.played), 224.0f,
        y + 40.0f, 10.0f, false);
    put(label(won ? 1091 : 1084, "Win percentage:") + " " + std::to_string(percent) + "%", 224.0f,
        y + 60.0f, 10.0f, false);
    put(label(won ? 1092 : 1085, "Date:") + " " + cake_stats.date, 448.0f, y, 10.0f, false);
    put(label(won ? 1126 : 1129, "Games won:") + " " + std::to_string(cake_stats.won), 448.0f,
        y + 40.0f, 10.0f, false);
    for (const UiButton& button : result_buttons) append_button(result_draws, button, 11.0f);
    rebuild_overlay();
}

// Um PNG dos recursos do PurblePlace.exe (--exe), guardado junto das outras texturas.
SDL_Texture* App::load_exe_png(const char* name) {
    const std::string key = std::string("exe:") + name;
    if (const auto it = sheet_cache.find(key); it != sheet_cache.end()) return it->second;
    if (exe_path.empty()) return nullptr;
    std::string error;
    const auto pe = PeImage::load(exe_path, error);
    if (!pe) return nullptr;
    for (const auto& entry : pe->resources()) {
        if (entry.type != "PNG" || entry.name != name) continue;
        const auto bytes = pe->read(entry);
        SDL_Surface* image = IMG_Load_IO(SDL_IOFromConstMem(bytes.data(), bytes.size()), true);
        if (image == nullptr) return nullptr;
        SDL_Texture* texture = SDL_CreateTextureFromSurface(renderer, image);
        SDL_DestroySurface(image);
        if (texture != nullptr) sheet_cache[key] = texture;
        return texture;
    }
    return nullptr;
}
