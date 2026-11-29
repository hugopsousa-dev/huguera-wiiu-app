# Huguera Traduções — app para Wii U

App para Wii U (Aroma) que leva as traduções PT-BR do projeto Huguera direto para o console, sem precisar de computador.

Traduções disponíveis: https://hugopsousa-dev.github.io/

## Etapas

| Etapa | O que faz | Estado |
|---|---|---|
| 1 | Mostra o catálogo, detecta os jogos instalados (USB ou memória interna), confere os arquivos originais por SHA-256 e indica se a tradução já está no SD. Avisa quando o jogo não está no pendrive conectado. **Somente leitura.** | **validada no console (29/11/2026)** |
| 2 | Gera a tradução no próprio console (deltas BPS, montagem do archive, conferência por SHA-256). | planejada |
| 3 | Instala no SD em pedaços conferidos, retomando se for interrompida. Troca do executável sempre com confirmação. | planejada |
| 4 | Baixa catálogo e atualizações pela internet, direto no console. | planejada |

## Instalação (etapa 1)

1. Baixe o pacote mais recente na aba **Actions** (artefato `huguera-wiiu-app`) ou em **Releases**.
2. Copie a pasta `wiiu` do pacote para a raiz do cartão SD. O app fica em `sd:/wiiu/apps/huguera/huguera.wuhb`.
3. No Wii U com Aroma, abra **Huguera Traducoes** no menu.

Controles: Cima/Baixo escolhem o jogo, **A** faz a conferência rápida, **X** a completa (arquivos grandes levam alguns minutos), **Y** atualiza, **B** cancela uma conferência, **HOME** sai.

## Princípios

- O app nunca distribui arquivos dos jogos: tudo é gerado a partir da cópia do próprio jogador.
- Nada é gravado sem confirmação, e toda gravação é conferida.

## Compilar

Requer devkitPro (wut) e [libmocha](https://github.com/wiiu-env/libmocha). A compilação automática está em `.github/workflows/compilar.yml`.

```bash
make
```
