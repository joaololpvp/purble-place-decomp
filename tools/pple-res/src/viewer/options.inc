// Menu de opcoes do jogo do bolo e partida salva. Incluido no fim de overlays.cpp.

std::string App::options_path(const char* name) const {
    char* base = SDL_GetPrefPath("pple", "purbleplace");
    if (base == nullptr) return {};
    const std::string path = std::string(base) + name;
    SDL_free(base);
    return path;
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
    cakes_one_cake_at_a_time = opt_one_cake;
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
void App::options_update() {
    if (!options_visible()) options_open = false;
    std::string key = !options_visible() ? "" : "g";
    if (options_open) {
        key = "o" + std::to_string(opt_difficulty) + std::to_string(edit_one_cake) +
              std::to_string(edit_sound) + std::to_string(edit_tips) + std::to_string(edit_continue);
    }
    if (key == options_key) return;
    options_key = key;
    free_direct(options_draws);
    options_buttons.clear();
    if (key.empty()) return;
    load_tip_styles();
    const auto add = [&](const char* id, float x, float y, float w, float h,
                         const std::string& label, const std::string& detail) {
        UiButton b;
        b.id = id;
        b.rect = SDL_FRect{x, y, w, h};
        b.label = label;
        b.detail = detail;
        options_buttons.push_back(b);
    };
    if (!options_open) {
        add("open", 358.0f, 4.0f, 84.0f, 30.0f, "Opções", "");
    } else {
        const auto yes = [](bool v) { return std::string(v ? "Sim" : "Não"); };
        static const char* levels[] = {"Fácil", "Médio", "Difícil"};
        append_panel(options_draws, 230.0f, 24.0f, 340.0f, 448.0f);
        append_text(options_draws, green_style().title_face, 14.0f, green_style().title_colour,
                    "Opções do jogo", 246.0f, 38.0f, 0.0f);
        add("level", 250.0f, 66.0f, 300.0f, 54.0f,
            std::string("Dificuldade: ") + levels[opt_difficulty], "Mudar começa uma partida nova");
        add("one", 250.0f, 126.0f, 300.0f, 54.0f, "Um bolo de cada vez: " + yes(edit_one_cake),
            "Vale no Médio e no Difícil");
        add("sound", 250.0f, 186.0f, 300.0f, 48.0f, "Tocar sons: " + yes(edit_sound), "");
        add("tips", 250.0f, 240.0f, 300.0f, 48.0f, "Mostrar dicas: " + yes(edit_tips), "");
        add("keep", 250.0f, 294.0f, 300.0f, 48.0f,
            "Sempre continuar jogos salvos: " + yes(edit_continue), "");
        add("ok", 250.0f, 400.0f, 145.0f, 44.0f, "OK", "");
        add("cancel", 405.0f, 400.0f, 145.0f, 44.0f, "Cancelar", "");
    }
    for (const UiButton& b : options_buttons) append_button(options_draws, b, 11.0f);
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
    const int current = screen == Screen::ComfyCakes ? cakes_difficulty : 0;
    if (id == "open") {
        options_open = true;
        opt_difficulty = current;
        edit_one_cake = opt_one_cake;
        edit_sound = opt_sound;
        edit_tips = opt_tips;
        edit_continue = opt_continue;
    } else if (id == "level") {
        opt_difficulty = (opt_difficulty + 1) % 3;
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
    } else if (id == "ok") {
        options_open = false;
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
        if (!tips_enabled) hide_tip();
        cakes_one_cake_at_a_time = opt_one_cake;
        if (level_changed || (one_changed && screen == Screen::ComfyCakes && cakes_difficulty != 0))
            start_cakes(opt_difficulty);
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
    out << 1 << ' ' << cakes_difficulty << ' ' << cakes_single_cake << ' ' << cakes_current_slot << ' '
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
        score = 0, minimum = 0, paper = 0, seen = 0, clock_slides = 0, started = 0, clear = 0;
    in >> version >> level >> single >> slot >> correct >> missed >> moves >> slides >> score >>
        minimum >> paper >> seen >> clock_slides >> started >> clear;
    int types[6] = {};
    for (int& type : types) in >> type;
    pple::Cake target;
    std::size_t count = 0;
    if (!in || version != 1 || level < 0 || level > 2 || !read_cake(in, target) || !(in >> count) ||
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
