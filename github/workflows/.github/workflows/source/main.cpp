#include <switch.h>
#include <filesystem>
#include <fstream>
#include <vector>
#include <string>
#include <algorithm>
#include <cstdio>

namespace fs = std::filesystem;

const std::string TITLE_ID   = "0100C49025D3E000"; // EA SPORTS FC 27
const std::string MODS_DIR   = "sdmc:/mods/fc27";
const std::string TARGET_DIR = "sdmc:/atmosphere/contents/" + TITLE_ID;
const std::string STATE_FILE = TARGET_DIR + "/active_mod.txt";

std::vector<std::string> scanMods() {
    std::vector<std::string> mods;
    std::error_code ec;
    fs::create_directories(MODS_DIR, ec);

    for (const auto& entry : fs::directory_iterator(MODS_DIR, ec)) {
        if (entry.is_directory(ec)) {
            mods.push_back(entry.path().filename().string());
        }
    }
    std::sort(mods.begin(), mods.end());
    return mods;
}

std::string getActiveMod() {
    std::ifstream in(STATE_FILE);
    std::string name;
    if (in && std::getline(in, name) && !name.empty()) {
        return name;
    }
    return "Nenhum (Vanilla)";
}

bool disableMods() {
    std::error_code ec;
    fs::remove_all(TARGET_DIR + "/romfs", ec);
    fs::remove_all(TARGET_DIR + "/exefs", ec);
    fs::remove(STATE_FILE, ec);
    return true;
}

bool installMod(const std::string& modName) {
    std::error_code ec;
    disableMods();
    fs::create_directories(TARGET_DIR, ec);

    fs::path srcBase = fs::path(MODS_DIR) / modName;
    bool copiedAnything = false;

    if (fs::exists(srcBase / "romfs", ec)) {
        fs::copy(srcBase / "romfs", TARGET_DIR + "/romfs",
                 fs::copy_options::recursive | fs::copy_options::overwrite_existing, ec);
        if (!ec) copiedAnything = true;
    }

    if (fs::exists(srcBase / "exefs", ec)) {
        fs::copy(srcBase / "exefs", TARGET_DIR + "/exefs",
                 fs::copy_options::recursive | fs::copy_options::overwrite_existing, ec);
        if (!ec) copiedAnything = true;
    }

    if (copiedAnything) {
        std::ofstream out(STATE_FILE);
        out << modName;
    }
    return copiedAnything;
}

void drawUI(const std::vector<std::string>& mods, int selected, const std::string& statusMsg) {
    consoleClear();
    printf("\x1b[1;36m====================================================\x1b[0m\n");
    printf("\x1b[1;37m   FC 27 MOD MANAGER NX  |  TitleID: %s\x1b[0m\n", TITLE_ID.c_str());
    printf("\x1b[1;36m====================================================\x1b[0m\n\n");

    printf(" Mod Ativo: \x1b[1;32m%s\x1b[0m\n", getActiveMod().c_str());
    printf(" Pasta de Mods: \x1b[0;33m%s/<nome_do_mod>/romfs\x1b[0m\n\n", MODS_DIR.c_str());

    if (mods.empty()) {
        printf(" \x1b[1;31mNenhum mod encontrado.\x1b[0m\n");
        printf(" Crie pastas em sdmc:/mods/fc27/SeuMod/romfs e aperte Y.\n");
    } else {
        printf(" Selecione um mod:\n\n");
        for (size_t i = 0; i < mods.size(); ++i) {
            if ((int)i == selected) {
                printf("  \x1b[1;32m> %s\x1b[0m\n", mods[i].c_str());
            } else {
                printf("    %s\n", mods[i].c_str());
            }
        }
    }

    printf("\n\x1b[1;36m----------------------------------------------------\x1b[0m\n");
    printf(" [A] Ativar Mod   [X] Desativar (Vanilla)   [Y] Atualizar   [+] Sair\n");
    if (!statusMsg.empty()) {
        printf("\n Status: \x1b[1;33m%s\x1b[0m\n", statusMsg.c_str());
    }
    consoleUpdate(NULL);
}

int main(int argc, char* argv[]) {
    consoleInit(NULL);

    padConfigureInput(1, HidNpadStyleSet_NpadStandard);
    PadState pad;
    padInitializeDefault(&pad);

    std::vector<std::string> mods = scanMods();
    int selected = 0;
    std::string statusMsg = "Pronto.";

    drawUI(mods, selected, statusMsg);

    while (appletMainLoop()) {
        padUpdate(&pad);
        u64 kDown = padGetButtonsDown(&pad);

        if (kDown & HidNpadButton_Plus) break;

        bool redraw = false;

        if ((kDown & HidNpadButton_Down) && !mods.empty()) {
            selected = (selected + 1) % (int)mods.size();
            redraw = true;
        }
        if ((kDown & HidNpadButton_Up) && !mods.empty()) {
            selected = (selected - 1 + (int)mods.size()) % (int)mods.size();
            redraw = true;
        }
        if (kDown & HidNpadButton_Y) {
            mods = scanMods();
            selected = 0;
            statusMsg = "Lista de mods atualizada.";
            redraw = true;
        }
        if ((kDown & HidNpadButton_A) && !mods.empty()) {
            statusMsg = "Instalando " + mods[selected] + "... Aguarde.";
            drawUI(mods, selected, statusMsg);

            if (installMod(mods[selected])) {
                statusMsg = "Mod '" + mods[selected] + "' ativado com sucesso!";
            } else {
                statusMsg = "Erro: pasta 'romfs' ou 'exefs' nao encontrada nesse mod.";
            }
            redraw = true;
        }
        if (kDown & HidNpadButton_X) {
            disableMods();
            statusMsg = "Mods removidos! Jogo voltou para Vanilla.";
            redraw = true;
        }

        if (redraw) {
            drawUI(mods, selected, statusMsg);
        }
    }

    consoleExit(NULL);
    return 0;
}

