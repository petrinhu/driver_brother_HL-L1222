# Brother HL-L1222 — Especificações de Hardware

Fonte oficial: catálogo Brother Brasil, código `CD0110PSESLV2` (junho/2025).
URL pública: https://www.brother.com.br/products/hll1222

> Documento de referência canônica. Toda decisão de design do driver
> (encoder, daemon, PPD, filtro CUPS) deve respeitar estes limites.
> Divergência implica abrir AUD em `TODO.md`.

## Impressão

| Atributo | Valor |
| :--- | :--- |
| Tecnologia | Laser eletrofotográfico monocromática |
| Resolução máxima | 600 × 600 dpi |
| Velocidade | 20 ppm (A4) / 21 ppm (Carta) |
| Tempo da primeira página | < 10 s |
| Duplex automático | **Não** (simplex) |

## Manuseio de papel

| Atributo | Valor |
| :--- | :--- |
| Capacidade entrada | 150 folhas (bandeja única) |
| Capacidade saída | 50 folhas |
| Tamanhos | A4, Carta, Ofício, Fólio, Executivo, A5, B5 |
| Tipos de mídia | Papel comum, papel reciclado |
| Gramatura | 65 a 105 g/m² (17 a 28 lb) |

## Sistema

| Atributo | Valor |
| :--- | :--- |
| Processador | 200 MHz |
| Memória RAM interna | **1 MB** |
| Memória opcional | Indisponível |
| Linguagem de impressora | Brother proprietária (RLE + PJL framing — vide épico E1) |
| Sistemas suportados | Windows 10/11, Server 2016/19/22, **Linux** |

## Conectividade

| Atributo | Valor |
| :--- | :--- |
| Interface | **USB 2.0 Full-Speed** |
| Throughput teórico USB | 12 Mbit/s ≈ 1.5 MB/s |
| Rede ethernet | Não |
| Wi-Fi / Bluetooth | Não |

## Volume e ciclo

| Atributo | Valor |
| :--- | :--- |
| Ciclo máximo mensal | 12 000 páginas |
| Volume mensal recomendado | 2 000 páginas |
| Toner padrão (TN116) | 1 500 páginas |
| Cilindro (DR116) | 10 000 páginas |

## Físico e energia

| Atributo | Valor |
| :--- | :--- |
| Dimensões (L × P × A) | 340 × 238 × 189 mm |
| Peso | 4,6 kg |
| Voltagem | 110-120 V CA / 50-60 Hz |
| Ruído em impressão | 51 dB |

## Implicações de engenharia

1. **Buffer da impressora ≈ 1 MB**. Driver MUST aplicar backpressure: a 600 dpi
   uma página A4 raster crua = ~8.7 MB → impossível enviar inteira sem
   compressão + chunking + ack.
2. **USB 2.0 Full-Speed (1.5 MB/s)**. Página comprimida (RLE) típica
   100-300 KB → ~0.1-0.2 s/página de transmissão pura. Stress tests devem
   calibrar throughput a esse teto.
3. **Encoder MUST suportar apenas 300 dpi e 600 dpi**. Resoluções maiores
   excedem hardware; PPD não deve oferecer.
4. **Sem duplex de hardware**. Todo suporte a impressão frente-e-verso é
   manual (split do job em ímpar + reinserção). PPD não declara `*Duplex`.
5. **Sem rede**. Driver é localhost-only via USB; ITelemetry/socket Unix
   permanece local.
6. **Tipos de papel**. PPD declara apenas comum/reciclado (sem etiquetas,
   transparências, envelopes pesados).

## Comportamento observado em reverse engineering (E1)

> Detalhes em `docs/research/protocol_mapping.md`.

- Job começa com `\x1B%-12345X@PJL JOB NAME="..."\n@PJL ENTER LANGUAGE=PCL\n`.
- Raster comprimido em RLE byte-pair: `(count, byte)` repetido até 255.
- Job termina com `\x1B%-12345X` (footer PJL).
- Não há suporte a PCL5e/6 nem PostScript no firmware da L1222.
