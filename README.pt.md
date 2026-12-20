# FlyJSim Boeing 727-100 V3.31 — Pacote de compatibilidade e desempenho para X-Plane 12

[English](README.md) | [简体中文](README.zh.md) | [Deutsch](README.de.md) | [Français](README.fr.md) | [Español](README.es.md) | [Italiano](README.it.md) | **Português** | [Русский](README.ru.md) | [日本語](README.ja.md) | [한국어](README.ko.md)

> **Scripts comunitários não oficiais de compatibilidade, manuais de desempenho testados em voo, cartões de cockpit e análise técnica para o FlyJSim 727-100 V3.31 (`B721`) no X-Plane 12.**  
> **Apenas para simulação de voo. Sem afiliação com a FlyJSim ou Laminar Research.**  
> Este repositório não distribui arquivos protegidos por direitos autorais (`.acf`, `.afl`, `.obj`, texturas, áudio ou módulos SASL criptografados).

---

## Conteúdo

| Caminho | Descrição |
| :--- | :--- |
| `scripts/FJS721_XP12_Trim.lua` | Sincronização do compensador do estabilizador sob override do SASL + ajustes padrão de motor XP12 1100 (`acf_throtmax_FWD` por altitude, TSFC JT8D-9 de 4 pontos, marcha lenta). |
| `scripts/FJS721_XP12_AP.lua` | 11 comandos mapeáveis do piloto automático SP-50 (`FJS721/AP/*`). |
| `scripts/FJS721_XP12_Gauges.lua` | Compensação visual do fluxo de combustível em baixo regime (`< 1.350 lb/h`, apenas ponteiro). |
| [`scripts/FJS721_XP12_Oil.lua`](docs/OIL_INDICATION.md) | Indicação experimental da pressão do óleo durante a partida no solo. |
| `docs/FJS727-100_XP12_Performance_Manual_EN.pdf` | Manual de desempenho A5 de 15 páginas (inglês, rodapé vermelho: `FOR FLIGHT SIMULATION ONLY`). |
| `docs/FJS727-100_XP12_Performance_Manual_ZH.pdf` | Manual de desempenho A5 de 15 páginas (chinês). |
| `docs/FJS727-100_XP12_Bug_Cards_EN.pdf` | Cartões imprimíveis de cockpit A5 (3 páginas: decolagem/subida, cruzeiro, pouso — inglês). |
| `docs/FJS727-100_XP12_Bug_Cards_ZH.pdf` | Cartões imprimíveis de cockpit A5 (3 páginas — chinês). |
| `docs/GAP_ANALYSIS_ZH.md` | Estado técnico detalhado e diferenças em relação ao 727-100 / JT8D-9 real (em chinês). |
| `data/FJS727-100_XP12_Performance_Data.json` | Conjunto completo de dados Round 6 (`56` baixa alt., `290` alta alt., `23` `Mmax`, `72` decolagem estática, `63` subida). |
| `data/csv/*.csv` | Tabelas de desempenho exportadas em formato CSV. |

---

## Instalação

1. Certifique-se de possuir uma cópia legal do **FlyJSim 727 Series Pro V3.31** (`_FJS_727_Series_Pro_100_V3.31/727-100.acf`) e o **FlyWithLua** instalado no X-Plane 12.
2. Copie os quatro scripts de `scripts/` para:
   ```text
   <X-Plane 12>/Resources/plugins/FlyWithLua/Scripts/
   ```
3. Todos os scripts verificam estritamente `PLANE_ICAO == "B721"` e o diretório `_fjs_727_series_pro_100_v3.31`, sem afetar outras aeronaves.

---

## Limitações conhecidas

- **Mach máximo em voo nivelado**: `Mmax = 0.877–0.878` (`FL290–FL310 @ 100k lb`) mesmo com `Mcrit = 0.900`, devido ao `acf_fuse_cd = 0.065` forçado pelo SASL.
- **Oscilação `ALT HOLD` do SP-50 em alta altitude**: micro-oscilação de trim de `~1,1 Hz` / `±0,030` dentro do SASL criptografado (`avgQ ≈ 0,17–0,20 °/s`, profundor `= 0`). Patches externos FlyWithLua foram rejeitados após testes devido a atraso de fase e *windup*; `FJS721_XP12_Trim.lua` permanece original.
- **Sem flat-rating > 15 °C** (limite do loader jet `1100` do XP12).
- **Manuais apenas para simulação** (sem cálculo V1 de comprimento de pista, cruzeiro não-ISA ou tabelas OEI).

---

## Licença

Licença MIT — aplicável apenas aos scripts, dados, documentação e PDFs originais deste repositório.
