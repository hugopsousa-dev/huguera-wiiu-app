// Huguera Traducoes - Etapa 1 (somente leitura)
// Mostra o catalogo, detecta os jogos instalados (USB ou memoria interna),
// confere os arquivos originais por SHA-256 e verifica se a traducao esta no SD.
// Nada e gravado no console nem no cartao.
//
// Observacao: a fonte do OSScreen e somente ASCII, por isso os textos na tela
// nao usam acentos.

#include <coreinit/cache.h>
#include <coreinit/memdefaultheap.h>
#include <coreinit/screen.h>
#include <mocha/mocha.h>
#include <vpad/input.h>
#include <whb/proc.h>

#include <cctype>
#include <cstdarg>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <sys/stat.h>

#include "catalogo.h"
#include "sha256.h"

#define VERSAO "0.1.1"

// ---------------------------------------------------------------- tela
static void *bufTv = nullptr, *bufDrc = nullptr;
static uint32_t tamTv = 0, tamDrc = 0;

static bool telaIniciar() {
    OSScreenInit();
    tamTv = OSScreenGetBufferSizeEx(SCREEN_TV);
    tamDrc = OSScreenGetBufferSizeEx(SCREEN_DRC);
    bufTv = MEMAllocFromDefaultHeapEx(tamTv, 0x100);
    bufDrc = MEMAllocFromDefaultHeapEx(tamDrc, 0x100);
    if (!bufTv || !bufDrc) return false;
    OSScreenSetBufferEx(SCREEN_TV, bufTv);
    OSScreenSetBufferEx(SCREEN_DRC, bufDrc);
    OSScreenEnableEx(SCREEN_TV, TRUE);
    OSScreenEnableEx(SCREEN_DRC, TRUE);
    return true;
}

static void telaFinalizar() {
    if (bufTv) MEMFreeToDefaultHeap(bufTv);
    if (bufDrc) MEMFreeToDefaultHeap(bufDrc);
    bufTv = bufDrc = nullptr;
}

static void telaLimpar() {
    OSScreenClearBufferEx(SCREEN_TV, 0x10141CFF);
    OSScreenClearBufferEx(SCREEN_DRC, 0x10141CFF);
}

static void telaLinha(int linha, const char *fmt, ...) {
    char txt[128];
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(txt, sizeof(txt), fmt, ap);
    va_end(ap);
    OSScreenPutFontEx(SCREEN_TV, 0, linha, txt);
    OSScreenPutFontEx(SCREEN_DRC, 0, linha, txt);
}

static void telaMostrar() {
    DCFlushRange(bufTv, tamTv);
    DCFlushRange(bufDrc, tamDrc);
    OSScreenFlipBuffersEx(SCREEN_TV);
    OSScreenFlipBuffersEx(SCREEN_DRC);
}

// ---------------------------------------------------------------- controle
static uint32_t lerBotoes() {
    VPADStatus st;
    VPADReadError erro;
    if (VPADRead(VPAD_CHAN_0, &st, 1, &erro) == 1 && erro == VPAD_READ_SUCCESS) return st.trigger;
    return 0;
}

// ---------------------------------------------------------------- arquivos
static bool existe(const std::string &p) {
    struct stat s;
    return stat(p.c_str(), &s) == 0;
}

static std::string minusculo(const char *s) {
    std::string r(s);
    for (auto &c : r) c = (char)tolower((unsigned char)c);
    return r;
}

enum Local { NAO_INSTALADO, USB, MLC };

struct Estado {
    Local local = NAO_INSTALADO;
    bool temUpdate = false;
    bool modNoSd = false;
    std::string resultado[4];
};

static Estado estados[NUM_JOGOS];
static bool mochaOk = false;

static std::string pastaTitulo(const Jogo &j, Local l) {
    std::string tid = minusculo(j.titleId);
    std::string base = (l == USB) ? "storage_usb:/usr/title/" : "storage_mlc:/usr/title/";
    return base + tid.substr(0, 8) + "/" + tid.substr(8) + "/";
}

static void detectar(int i) {
    const Jogo &j = CATALOGO[i];
    Estado &e = estados[i];
    e = Estado();
    if (mochaOk) {
        for (Local l : {USB, MLC}) {
            if (existe(pastaTitulo(j, l) + j.entradas[0].caminho)) {
                e.local = l;
                break;
            }
        }
        std::string baixo = minusculo(j.titleId).substr(8);
        e.temUpdate = existe("storage_usb:/usr/title/0005000e/" + baixo) ||
                      existe("storage_mlc:/usr/title/0005000e/" + baixo);
    }
    std::string sd = "fs:/vol/external01/wiiu/sdcafiine/";
    e.modNoSd = existe(sd + j.titleId + "/" + j.pastaMod) ||
                existe(sd + minusculo(j.titleId) + "/" + j.pastaMod);
}

// Calcula o SHA-256 de 'limite' bytes (0 = arquivo inteiro), com progresso na tela.
// Retorna "" se cancelado ou com erro (mensagem em 'erro').
static std::string hashArquivo(const std::string &caminho, uint64_t limite, const char *rotulo,
                               std::string &erro) {
    FILE *f = fopen(caminho.c_str(), "rb");
    if (!f) {
        erro = "nao abriu";
        return "";
    }
    struct stat s;
    uint64_t total = (stat(caminho.c_str(), &s) == 0) ? (uint64_t)s.st_size : 0;
    if (limite && limite < total) total = limite;
    const size_t TAM = 1024 * 1024;
    uint8_t *buf = (uint8_t *)malloc(TAM);
    if (!buf) {
        fclose(f);
        erro = "sem memoria";
        return "";
    }
    Sha256 h;
    uint64_t lido = 0;
    uint32_t quadro = 0;
    while (lido < total) {
        size_t pedir = (size_t)((total - lido) < TAM ? (total - lido) : TAM);
        size_t n = fread(buf, 1, pedir, f);
        if (n == 0) break;
        h.update(buf, n);
        lido += n;
        if ((++quadro & 15) == 0) {
            if (!WHBProcIsRunning() || (lerBotoes() & VPAD_BUTTON_B)) {
                erro = "cancelado";
                break;
            }
            telaLimpar();
            telaLinha(1, "Conferindo %s", rotulo);
            telaLinha(3, "%3d%%  (%llu de %llu MB)", (int)(lido * 100 / (total ? total : 1)),
                      (unsigned long long)(lido >> 20), (unsigned long long)(total >> 20));
            telaLinha(5, "B = cancelar");
            telaMostrar();
        }
    }
    free(buf);
    fclose(f);
    if (!erro.empty()) return "";
    if (lido != total) {
        erro = "leitura curta";
        return "";
    }
    char hex[65];
    h.hex(hex);
    return hex;
}

static void conferir(int i, bool completo) {
    const Jogo &j = CATALOGO[i];
    Estado &e = estados[i];
    if (e.local == NAO_INSTALADO) return;
    std::string base = pastaTitulo(j, e.local);
    for (int k = 0; k < j.numEntradas && k < 4; k++) {
        const Entrada &en = j.entradas[k];
        std::string erro;
        const char *nome = strrchr(en.caminho, '/') ? strrchr(en.caminho, '/') + 1 : en.caminho;
        std::string caminho = base + en.caminho;
        if (!existe(caminho)) {
            e.resultado[k] = std::string(nome) + ": NAO ENCONTRADO";
            continue;
        }
        bool rapido = !completo && en.cabecalhoBytes && en.cabecalhoSha256;
        std::string h = hashArquivo(caminho, rapido ? en.cabecalhoBytes : 0, nome, erro);
        if (h.empty()) {
            e.resultado[k] = std::string(nome) + ": " + erro;
            if (erro == "cancelado") return;
            continue;
        }
        const char *situacao;
        if (rapido)
            situacao = (h == en.cabecalhoSha256) ? "revisao certa (rapida)" : "REVISAO DIFERENTE";
        else if (en.sha256Original && h == en.sha256Original)
            situacao = "ORIGINAL OK";
        else if (en.sha256Traduzido && h == en.sha256Traduzido)
            situacao = "ja traduzido";
        else if (en.sha256Original)
            situacao = "DIFERENTE do esperado";
        else
            situacao = "sem referencia";
        e.resultado[k] = std::string(nome) + ": " + situacao + " " + h.substr(0, 12);
    }
}

// ---------------------------------------------------------------- interface
static void desenhar(int sel) {
    telaLimpar();
    telaLinha(0, "HUGUERA TRADUCOES  v" VERSAO "   (somente leitura)");
    if (!mochaOk) telaLinha(1, "Aviso: Mocha indisponivel - use o Aroma para ver os jogos.");
    int l = 2;
    for (int i = 0; i < NUM_JOGOS; i++) {
        const Estado &e = estados[i];
        const char *onde = e.local == USB ? "USB" : e.local == MLC ? "interna" : "nao instalado";
        telaLinha(l++, "%s %s (%s)", i == sel ? ">" : " ", CATALOGO[i].nome, CATALOGO[i].regiao);
        telaLinha(l++, "     Jogo: %-13s Atualizacao do jogo: %-3s Traducao no SD: %s", onde,
                  e.temUpdate ? "sim" : "nao", e.modNoSd ? "SIM" : "nao");
    }
    l++;
    const Estado &e = estados[sel];
    for (int k = 0; k < 4; k++)
        if (!e.resultado[k].empty()) telaLinha(l++, "  %s", e.resultado[k].c_str());
    bool faltaJogo = false;
    for (int i = 0; i < NUM_JOGOS; i++)
        if (estados[i].local == NAO_INSTALADO) faltaJogo = true;
    if (faltaJogo) {
        telaLinha(14, "Jogo nao instalado? Ele precisa estar no pendrive/HD conectado.");
        telaLinha(15, "Desligue o console, conecte o pendrive do jogo e abra o app de novo.");
    }
    telaLinha(16, "Cima/Baixo escolher  A conferir rapido  X conferir completo");
    telaLinha(17, "Y atualizar  HOME sair");
    telaMostrar();
}

int main() {
    WHBProcInit();
    if (!telaIniciar()) {
        WHBProcShutdown();
        return 0;
    }
    if (Mocha_InitLibrary() == MOCHA_RESULT_SUCCESS) {
        mochaOk = true;
        Mocha_MountFS("storage_usb", nullptr, "/vol/storage_usb01");
        Mocha_MountFS("storage_mlc", nullptr, "/vol/storage_mlc01");
    }
    for (int i = 0; i < NUM_JOGOS; i++) detectar(i);

    int sel = 0;
    while (WHBProcIsRunning()) {
        uint32_t b = lerBotoes();
        if (b & VPAD_BUTTON_DOWN) sel = (sel + 1) % NUM_JOGOS;
        if (b & VPAD_BUTTON_UP) sel = (sel + NUM_JOGOS - 1) % NUM_JOGOS;
        if (b & VPAD_BUTTON_A) conferir(sel, false);
        if (b & VPAD_BUTTON_X) conferir(sel, true);
        if (b & VPAD_BUTTON_Y)
            for (int i = 0; i < NUM_JOGOS; i++) detectar(i);
        desenhar(sel);
    }

    if (mochaOk) {
        Mocha_UnmountFS("storage_usb");
        Mocha_UnmountFS("storage_mlc");
        Mocha_DeInitLibrary();
    }
    telaFinalizar();
    WHBProcShutdown();
    return 0;
}
