// Catálogo de traduções Huguera (espelha ferramentas_wiiu/jogos.json).
// Etapa 1: embutido no app. Etapa 4: baixado do GitHub Pages.
#pragma once
#include <cstdint>

struct Entrada {
    const char *caminho;          // relativo à pasta do título (ex.: "content/archive00.lnk")
    uint64_t bytes;               // 0 = desconhecido
    const char *sha256Original;   // nullptr = sem referência
    const char *sha256Traduzido;  // nullptr = não se aplica
    uint32_t cabecalhoBytes;      // 0 = sem conferência rápida
    const char *cabecalhoSha256;
};

struct Jogo {
    const char *nome;
    const char *regiao;
    const char *titleId;   // 16 dígitos hex, maiúsculo
    const char *pastaMod;  // pasta em sd:/wiiu/sdcafiine/<TID>/
    const Entrada *entradas;
    int numEntradas;
};

static const Entrada ENTRADAS_FATAL_FRAME[] = {
    {"content/archive00.lnk", 3699120128ULL,
     "f40a2239f7aef88503a86cb1868b2eba006a056b10e669da3b9e29b3bab42743", nullptr,
     139584, "ded12e80256f71c0d28b50d5539c51b1aacb564330a4ee05cbef28a75b2849e4"},
    {"code/lens5_cafe.rpx", 11440896ULL,
     "19eb66c3141143901282f1ca1ceac97a7f941702ff9671dcd5b270c93a452fac",
     "616b67fb3947c964c1af886aeebbbefeca59d8d70f75f0374be54005e5c39c63", 0, nullptr},
};

static const Entrada ENTRADAS_NFS[] = {
    {"content/UI/LANGUAGE/0001.BNDL", 0, nullptr, nullptr, 0, nullptr},
    {"content/UI/LANGUAGE/1690132/0001.BNDL", 0, nullptr, nullptr, 0, nullptr},
};

static const Entrada ENTRADAS_DXHR[] = {
    {"content/bigfile-wiiu.000", 0, nullptr, nullptr, 0, nullptr},
    {"content/bigfile-wiiu.024", 0, nullptr, nullptr, 0, nullptr},
};

static const Jogo CATALOGO[] = {
    {"Fatal Frame: Maiden of Black Water", "EUR", "00050000101D3F00", "PTBR", ENTRADAS_FATAL_FRAME, 2},
    {"Need for Speed: Most Wanted U", "USA", "0005000010128800", "NFS-MWU-PTBR", ENTRADAS_NFS, 2},
    {"Deus Ex: Human Revolution DC", "USA", "000500001012BA00", "PTBR", ENTRADAS_DXHR, 2},
};
static const int NUM_JOGOS = sizeof(CATALOGO) / sizeof(CATALOGO[0]);
