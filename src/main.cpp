#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/stat.h>
#include <vector>
#include <string>
#include <sstream>
#include <iomanip>
#include <algorithm>

#include <orbis/libkernel.h>
#include <orbis/Sysmodule.h>
#include <orbis/Bgft.h>
#include <curl/curl.h>
#include <openssl/sha.h>
#include <SDL2/SDL.h>
#include <SDL2/SDL_ttf.h>

const std::string URL_CATALOGO = "https://raw." "githubusercontent.com" "/guguualvesdearaujoo18-arch/ps4-ports/main/catalogo.json";

enum StatusArquivo {
    ARQUIVO_OK,
    ARQUIVO_FALTANDO,
    ARQUIVO_INVALIDO
};

struct PortItem {
    std::string id;
    std::string nome;
    std::string pastaEsperada;
    std::string arquivoObrigatorio;
    long long tamanhoMinimo;
    std::string magicHex;
    std::string sha256_16mb;
    std::string urlPkg;
    StatusArquivo status;
};

void criarPastas(const std::string& path) {
    std::string tmp = path;
    for (size_t i = 1; i < tmp.size(); i++) {
        if (tmp[i] == '/') {
            tmp[i] = '\0';
            mkdir(tmp.c_str(), 0777);
            tmp[i] = '/';
        }
    }
    mkdir(tmp.c_str(), 0777);
}

std::string toUpper(std::string s) {
    std::transform(s.begin(), s.end(), s.begin(), ::toupper);
    return s;
}

std::string toLower(std::string s) {
    std::transform(s.begin(), s.end(), s.begin(), ::tolower);
    return s;
}

std::string calcularSHA256Parcial(FILE* fp) {
    fseek(fp, 0, SEEK_SET);
    SHA256_CTX sha256;
    SHA256_Init(&sha256);

    const size_t LIMITE_16MB = 16 * 1024 * 1024;
    size_t totalLido = 0;
    std::vector<unsigned char> buffer(65536);

    while (totalLido < LIMITE_16MB) {
        size_t paraLer = std::min(buffer.size(), LIMITE_16MB - totalLido);
        size_t lido = fread(buffer.data(), 1, paraLer, fp);
        if (lido == 0) break;
        SHA256_Update(&sha256, buffer.data(), lido);
        totalLido += lido;
    }

    unsigned char hash[SHA256_DIGEST_LENGTH];
    SHA256_Final(hash, &sha256);

    std::stringstream ss;
    for (int i = 0; i < SHA256_DIGEST_LENGTH; i++) {
        ss << std::hex << std::setw(2) << std::setfill('0') << (int)hash[i];
    }
    return ss.str();
}

StatusArquivo verificarArquivoOriginal(const PortItem& item) {
    criarPastas(item.pastaEsperada);
    std::string caminhoCompleto = item.pastaEsperada + item.arquivoObrigatorio;

    struct stat st;
    if (stat(caminhoCompleto.c_str(), &st) != 0) {
        return ARQUIVO_FALTANDO;
    }

    if (st.st_size < item.tamanhoMinimo) {
        return ARQUIVO_INVALIDO;
    }

    FILE* fp = fopen(caminhoCompleto.c_str(), "rb");
    if (!fp) return ARQUIVO_FALTANDO;

    if (!item.magicHex.empty()) {
        size_t numBytes = item.magicHex.length() / 2;
        std::vector<unsigned char> header(numBytes);
        size_t lido = fread(header.data(), 1, numBytes, fp);
        if (lido < numBytes) {
            fclose(fp);
            return ARQUIVO_INVALIDO;
        }

        std::stringstream ss;
        for (size_t i = 0; i < numBytes; i++) {
            ss << std::hex << std::uppercase << std::setw(2) << std::setfill('0') << (int)header[i];
        }

        if (ss.str() != toUpper(item.magicHex)) {
            fclose(fp);
            return ARQUIVO_INVALIDO;
        }
    } else {
        unsigned char teste[64] = {0};
        fread(teste, 1, sizeof(teste), fp);
        bool tudoZero = true;
        for (int i = 0; i < 64; i++) {
            if (teste[i] != 0) { tudoZero = false; break; }
        }
        if (tudoZero) {
            fclose(fp);
            return ARQUIVO_INVALIDO;
        }
    }

    if (!item.sha256_16mb.empty()) {
        std::string hashCalculado = calcularSHA256Parcial(fp);
        if (toLower(hashCalculado) != toLower(item.sha256_16mb)) {
            fclose(fp);
            return ARQUIVO_INVALIDO;
        }
    }

    fclose(fp);
    return ARQUIVO_OK;
}

size_t writeStringCallback(void* contents, size_t size, size_t nmemb, std::string* userp) {
    userp->append((char*)contents, size * nmemb);
    return size * nmemb;
}

size_t writeFileCallback(void* ptr, size_t size, size_t nmemb, FILE* stream) {
    return fwrite(ptr, size, nmemb, stream);
}
std::string extrairCampoJson(const std::string& bloco, const std::string& chave) {
    std::string busca = "\"" + chave + "\"";
    size_t pos = bloco.find(busca);
    if (pos == std::string::npos) return "";
    pos = bloco.find(":", pos);
    if (pos == std::string::npos) return "";
    size_t inicio = bloco.find_first_not_of(" \t\n\r", pos + 1);
    if (inicio == std::string::npos) return "";
    if (bloco[inicio] == '"') {
        size_t q2 = bloco.find("\"", inicio + 1);
        return bloco.substr(inicio + 1, q2 - inicio - 1);
    } else {
        size_t fim = bloco.find_first_of(",}", inicio);
        return bloco.substr(inicio, fim - inicio);
    }
}

std::vector<PortItem> carregarCatalogo() {
    std::vector<PortItem> lista;
    CURL* curl = curl_easy_init();
    std::string jsonStr;

    if (curl) {
        curl_easy_setopt(curl, CURLOPT_URL, URL_CATALOGO.c_str());
        curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, writeStringCallback);
        curl_easy_setopt(curl, CURLOPT_WRITEDATA, &jsonStr);
        curl_easy_setopt(curl, CURLOPT_FOLLOWLOCATION, 1L);
        curl_easy_setopt(curl, CURLOPT_SSL_VERIFYPEER, 0L);
        curl_easy_perform(curl);
        curl_easy_cleanup(curl);
    }

    size_t pos = 0;
    while ((pos = jsonStr.find("{", pos + 1)) != std::string::npos) {
        size_t fim = jsonStr.find("}", pos);
        if (fim == std::string::npos) break;
        std::string bloco = jsonStr.substr(pos, fim - pos + 1);
        if (bloco.find("\"id\"") != std::string::npos) {
            PortItem p;
            p.id = extrairCampoJson(bloco, "id");
            p.nome = extrairCampoJson(bloco, "nome");
            p.pastaEsperada = extrairCampoJson(bloco, "pasta_esperada");
            p.arquivoObrigatorio = extrairCampoJson(bloco, "arquivo_obrigatorio");
            std::string tamStr = extrairCampoJson(bloco, "tamanho_minimo");
            p.tamanhoMinimo = tamStr.empty() ? 0 : std::stoll(tamStr);
            p.magicHex = extrairCampoJson(bloco, "magic_hex");
            p.sha256_16mb = extrairCampoJson(bloco, "sha256_16mb");
            p.urlPkg = extrairCampoJson(bloco, "url_pkg");
            p.status = verificarArquivoOriginal(p);
            lista.push_back(p);
        }
        pos = fim;
    }
    return lista;
}

bool baixarEInstalar(const PortItem& port) {
    mkdir("/data/pkg", 0777);
    std::string destino = "/data/pkg/" + port.id + ".pkg";
    FILE* fp = fopen(destino.c_str(), "wb");
    if (!fp) return false;

    CURL* curl = curl_easy_init();
    if (!curl) { fclose(fp); return false; }

    curl_easy_setopt(curl, CURLOPT_URL, port.urlPkg.c_str());
    curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, writeFileCallback);
    curl_easy_setopt(curl, CURLOPT_WRITEDATA, fp);
    curl_easy_setopt(curl, CURLOPT_FOLLOWLOCATION, 1L);
    curl_easy_setopt(curl, CURLOPT_SSL_VERIFYPEER, 0L);
    CURLcode res = curl_easy_perform(curl);
    curl_easy_cleanup(curl);
    fclose(fp);

    if (res != CURLE_OK) return false;

    OrbisBgftInitParams initParams;
    memset(&initParams, 0, sizeof(initParams));
    initParams.heapSize = 1024 * 1024;
    initParams.heap = (uint8_t*)malloc(initParams.heapSize);
    if (sceBgftServiceIntInit(&initParams) < 0) return false;

    OrbisBgftDownloadParamEx param;
    memset(&param, 0, sizeof(param));
    param.userId = 1;
    param.entitlementType = 5;
    param.id = port.id.c_str();
    param.contentUrl = destino.c_str();
    param.contentName = port.nome.c_str();
    param.skuId = "STORE";
    param.option = ORBIS_BGFT_TASK_OPT_DELETE_AFTER_INSTALL;

    int taskId = -1;
    if (sceBgftServiceIntDownloadRegisterTaskByStorageEx(&param, &taskId) >= 0 && taskId >= 0) {
        sceBgftServiceDownloadStartTask(taskId);
        return true;
    }
    return false;
}

void desenharTexto(SDL_Renderer* renderer, TTF_Font* font, const std::string& texto, int x, int y, SDL_Color cor) {
    if (!font || texto.empty()) return;
    SDL_Surface* surface = TTF_RenderUTF8_Blended(font, texto.c_str(), cor);
    if (!surface) return;
    SDL_Texture* texture = SDL_CreateTextureFromSurface(renderer, surface);
    SDL_Rect dst = { x, y, surface->w, surface->h };
    SDL_RenderCopy(renderer, texture, NULL, &dst);
    SDL_DestroyTexture(texture);
    SDL_FreeSurface(surface);
}

int main() {
    sceSysmoduleLoadModuleInternal(ORBIS_SYSMODULE_INTERNAL_NET);
    sceSysmoduleLoadModuleInternal(ORBIS_SYSMODULE_INTERNAL_HTTP);
    sceSysmoduleLoadModuleInternal(ORBIS_SYSMODULE_INTERNAL_SSL);
    sceSysmoduleLoadModuleInternal(ORBIS_SYSMODULE_INTERNAL_BGFT);
    sceSysmoduleLoadModuleInternal(ORBIS_SYSMODULE_INTERNAL_APPINSTUTIL);

    SDL_Init(SDL_INIT_VIDEO | SDL_INIT_GAMECONTROLLER);
    TTF_Init();

    SDL_Window* window = SDL_CreateWindow("PS4 Ports Store", 0, 0, 1920, 1080, 0);
    SDL_Renderer* renderer = SDL_CreateRenderer(window, -1, SDL_RENDERER_ACCELERATED);
    TTF_Font* fontTitulo = TTF_OpenFont("/app0/assets/font.ttf", 36);
    TTF_Font* fontItem = TTF_OpenFont("/app0/assets/font.ttf", 26);

    for (int i = 0; i < SDL_NumJoysticks(); ++i) {
        if (SDL_IsGameController(i)) SDL_GameControllerOpen(i);
    }

    std::vector<PortItem> ports = carregarCatalogo();
    int selecionado = 0;
    std::string statusMsg = "Cima/Baixo: Navegar | [X] Verificar e Instalar | [Triangulo] Re-escanear Pastas";

    bool rodando = true;
    SDL_Event e;

    while (rodando) {
        while (SDL_PollEvent(&e)) {
            if (e.type == SDL_CONTROLLERBUTTONDOWN) {
                if (e.cbutton.button == SDL_CONTROLLER_BUTTON_DPAD_UP && selecionado > 0) {
                    selecionado--;
                } else if (e.cbutton.button == SDL_CONTROLLER_BUTTON_DPAD_DOWN && selecionado < (int)ports.size() - 1) {
                    selecionado++;
                } else if (e.cbutton.button == SDL_CONTROLLER_BUTTON_Y) {
                    for (auto& p : ports) p.status = verificarArquivoOriginal(p);
                    statusMsg = "Assinaturas e pastas verificadas novamente!";
                } else if (e.cbutton.button == SDL_CONTROLLER_BUTTON_A && !ports.empty()) {
                    PortItem& atual = ports[selecionado];
                    atual.status = verificarArquivoOriginal(atual);
                    if (atual.status == ARQUIVO_FALTANDO) {
                        statusMsg = "FALTANDO: Coloque " + atual.arquivoObrigatorio + " em " + atual.pastaEsperada;
                    } else if (atual.status == ARQUIVO_INVALIDO) {
                        statusMsg = "BLOQUEADO: O arquivo em " + atual.pastaEsperada + " nao e um dump original valido!";
                    } else {
                        statusMsg = "Dump autenticado! Baixando " + atual.nome + "...";
                        if (baixarEInstalar(atual)) {
                            statusMsg = "Download concluido! Instalando nas notificacoes do PS4...";
                        } else {
                            statusMsg = "Erro ao baixar o PKG do servidor.";
                        }
                    }
                }
            }
        }

        SDL_SetRenderDrawColor(renderer, 18, 22, 33, 255);
        SDL_RenderClear(renderer);

        SDL_Color branco = {255, 255, 255, 255};
        SDL_Color verde = {80, 220, 120, 255};
        SDL_Color vermelho = {240, 85, 85, 255};
        SDL_Color laranja = {255, 150, 50, 255};
        SDL_Color amarelo = {255, 210, 75, 255};

        desenharTexto(renderer, fontTitulo, "PS4 NATIVE PORTS & RECOMPS STORE", 80, 50, branco);
        desenharTexto(renderer, fontItem, statusMsg, 80, 110, amarelo);

        int y = 190;
        for (size_t i = 0; i < ports.size(); i++) {
            if ((int)i == selecionado) {
                SDL_Rect selRect = { 70, y - 8, 1780, 75 };
                SDL_SetRenderDrawColor(renderer, 42, 55, 82, 255);
                SDL_RenderFillRect(renderer, &selRect);
            }

            std::string prefixo = ((int)i == selecionado) ? "> " : "  ";
            desenharTexto(renderer, fontItem, prefixo + ports[i].nome, 90, y, branco);

            if (ports[i].status == ARQUIVO_OK) {
                desenharTexto(renderer, fontItem, "[AUTENTICADO] Dump valido em " + ports[i].pastaEsperada, 1020, y, verde);
            } else if (ports[i].status == ARQUIVO_INVALIDO) {
                desenharTexto(renderer, fontItem, "[INVALIDO] Arquivo falso/corrompido!", 1020, y, laranja);
            } else {
                desenharTexto(renderer, fontItem, "[FALTA] " + ports[i].pastaEsperada + ports[i].arquivoObrigatorio, 1020, y, vermelho);
            }
            y += 90;
        }

        SDL_RenderPresent(renderer);
        SDL_Delay(16);
    }

    return 0;
}
