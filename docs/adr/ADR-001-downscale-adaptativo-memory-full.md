# ADR-001: Downscale adaptativo 600 -> 300 dpi para contornar MEMORY FULL

**Status:** Aceito
**Data:** 2026-06-02
**Decisores:** petrus (líder supremo do projeto), Caetano (CTO)
**Épico:** BUG-MEM / tarefa MEM.3.1
**Relacionado:** MEM.3.2 (erro honesto / rede de segurança), `docs/HARDWARE_SPEC.md` §182-186

---

## Contexto

A Brother HL-L1222 tem **1 MB de RAM**. Uma página A4 densa a 600 dpi 1bpp gera
um framebuffer descomprimido de **~4,15 MiB** (cerca de 4x a RAM disponível). O
firmware aceita o stream comprimido (engole >= 1,18 MiB sem reclamar), mas estoura
com `CODE=30016 MEMORY FULL` no momento do **render / page-eject**, não na
recepção.

As hipóteses de fluxo foram **refutadas empiricamente** (épico BUG-MEM):

- **H3 (handshake credit-based / HBP):** o oficial é fire-and-forget PCL, não
  existe crédito (MEM.1.4).
- **H6a (pacing / FIFO / backpressure):** o gargalo não é o FIFO de entrada, é a
  RAM de framebuffer de página. Papel laser não pausa no meio da página, então
  parcelar o envio não ajuda (MEM.1.5).
- O **driver oficial Brother falha idêntico** a 600 dpi em página densa.

Conclusão da investigação: o único caminho que **imprime** uma página densa é
**reduzir a resolução para 300 dpi** (A4 300 dpi 1bpp = ~1,04 MiB, cabe na
fronteira de 1 MB). Páginas esparsas (texto leve, contornos) continuam imprimindo
a 600 dpi porque o working-set comprimido + bands renderizadas ficam abaixo do
limite.

Forças em jogo:

- **Qualidade:** 600 dpi é o default desejado; queremos cair para 300 dpi só
  quando estritamente necessário.
- **Transparência:** o usuário não deve precisar agir, mas precisa saber que a
  qualidade caiu (não imprimir silenciosamente algo pior sem rastro).
- **Não-regressão:** o output a 600 dpi para páginas esparsas é hoje **byte-exato**
  contra a captura oficial (`tests/fixtures/golden/hello.prn`). Esse contrato não
  pode regredir.
- **Custo de host:** o PC que roda o filtro tem RAM de sobra; bufferizar uma
  página (~4 MB) é trivial.

---

## Decisão

Implementar **downscale adaptativo in-filter** no CUPS filter
`src/infra/cups/rastertobrother.cpp`:

1. **Decimação in-filter** (não re-render upstream, não PPD-only). A lógica mora
   onde o raster já está descomprimido. Zero mudança na cadeia CUPS, custo de
   host trivial.
2. **Kernel de decimação: OR 2x2.** Cada bloco de 2x2 pixels do raster 600 dpi
   vira 1 pixel 300 dpi; o pixel de saída é **preto se qualquer um dos 4 for
   preto**. Preserva traço fino (serifa, linha de tabela). Lossy intencional,
   aceitável para fallback.
3. **Detecção pré-encode (não durante o stream).** Bufferizar a página raster
   inteira, **estimar o footprint comprimido ANTES do primeiro band**, e decidir
   600 vs 300 antes de emitir qualquer byte de cabeçalho.
4. **Limiar agressivo ~900 KB.** Footprint estimado > ~900 KB dispara o downscale.
   Maximiza páginas que ficam em 600 dpi. A página-limite que ainda assim estoure
   é coberta pela rede de segurança (MEM.3.2, erro honesto `MEMORY FULL`).
5. **UX híbrido.** Auto-fallback silencioso para o usuário (sempre imprime, sem
   exigir ação), MAS com rastro: log no CUPS (stderr do filtro) com a mensagem
   `fallback 600->300 dpi (pagina densa, limite de RAM)` + notificação GUI
   opcional. Sempre imprime e sempre transparente.

---

## Opções consideradas

### Eixo A: onde aplicar o downscale

1. **Re-render upstream (2-pass via Ghostscript / pdftoraster a 300 dpi).**
   - Prós: raster nativo a 300 dpi, sem decimação lossy adicional.
   - Contras: exige reentrar na cadeia CUPS, reinvocar o rasterizador, decisão
     por página é difícil (a cadeia já decidiu a resolução no início do job),
     muito mais complexo e frágil. Descartado.
2. **PPD-only (oferecer só 300 dpi, ou default 300).**
   - Prós: trivial.
   - Contras: penaliza TODA página (até as esparsas que imprimiriam bem a 600).
     Não é adaptativo, é desistir de 600 dpi. Descartado.
3. **Decimação in-filter no `rastertobrother.cpp` (ESCOLHIDA).**
   - Prós: a lógica mora onde o raster já está; zero mudança na cadeia CUPS;
     decisão por página; custo de host trivial (~4 MB/página).
   - Contras: exige bufferizar a página (quebra o streaming linha-a-linha atual);
     decimação é lossy; o encoder e os comandos PJL/PCL precisam refletir 300 dpi
     de forma coerente.

### Eixo B: kernel de decimação

1. **OR 2x2 (ESCOLHIDO).** Qualquer preto -> preto. Preserva traço fino. Tende a
   "engordar" levemente. Ideal para texto/tabela mono.
2. **AND 2x2.** Só preto se todos os 4 forem pretos. Apaga traço fino, ilegível.
   Descartado.
3. **Subsample (pega 1 dos 4, ex. top-left).** Rápido mas perde metade do traço
   fino aleatoriamente. Descartado.
4. **Majority / threshold (>=2 de 4).** Compromisso, mas ainda perde serifa de
   1px. Descartado em favor de OR (preserva legibilidade máxima).

### Eixo C: como estimar o footprint comprimido (ver seção dedicada abaixo)

1. Heurística por black-pixel ratio.
2. Encode-to-memory e medir bytes reais.
3. Híbrido (peneira por ratio, confirma por encode).

### Eixo D: limiar

1. **Conservador (~700 KB):** mais margem, cai para 300 dpi mais cedo, perde mais
   páginas para 300.
2. **Agressivo (~900 KB) (ESCOLHIDO):** maximiza 600 dpi; a página extrema que
   estourar é capturada pela rede de segurança (MEM.3.2).

### Eixo E: UX

1. Silencioso total: imprime degradado sem avisar. Rejeitado (não transparente).
2. Bloqueante: pergunta ao usuário. Rejeitado (papel laser, fluxo de impressão
   não comporta prompt síncrono).
3. **Híbrido (ESCOLHIDO):** auto-fallback + log/notificação.

---

## Mudança de fluxo no `rastertobrother.cpp`

### Fluxo atual (streaming)

Hoje o loop principal (`main`, linhas ~199-260) faz, por página:

1. `cupsRasterReadHeader2` -> obtém `cupsWidth`, `cupsHeight`, `cupsBytesPerLine`.
2. Na primeira página: instancia `BrotherBlockEncoder(line_bytes, cfg, 128)` e
   emite `begin_stream()` (que escreve o PJL header + setup PCL **uma vez**).
3. Para cada linha: `cupsRasterReadPixels` -> `encoder.process_chunk(line)` ->
   `write_all`. O encoder bufferiza por band (128 linhas) e emite blocos.
4. Fim do job: `end_stream()`.

O encoder é **streaming**: ele não conhece a página inteira, e o `begin_stream()`
(que fixa a resolução no header) é emitido **antes** de qualquer linha ser lida.
Isso é incompatível com "decidir a resolução depois de ver a página inteira".

### Fluxo proposto (buffer-then-decide por página)

Para cada página, ANTES de instanciar/usar o encoder:

```
1. Ler o header PWG (como hoje), capturar width/height/bytes_per_line a 600dpi.
2. Bufferizar a pagina inteira:
     page_buf = vector<uint8_t>(height * bytes_per_line)
     ler todas as linhas via cupsRasterReadPixels para page_buf.
3. Estimar footprint comprimido a 600dpi (ver secao "Estimativa").
4. Decisao:
     if (footprint_estimado <= LIMIAR_900KB):
         resolucao = 600  (path inalterado, byte-exato)
         raster_final = page_buf
         line_bytes_final = bytes_per_line
         width_final = width ; height_final = height
     else:
         resolucao = 300
         raster_final = decimate_or_2x2(page_buf, width, height, bytes_per_line)
         width_final  = ceil(width/2)
         height_final = floor(height/2)   // ver nota linha impar
         line_bytes_final = ceil(width_final / 8)
         log stderr: "fallback 600->300 dpi (pagina densa, limite de RAM)"
         (notificacao GUI opcional via canal existente)
5. Ajustar JobConfig: cfg.resolution = resolucao.
6. Instanciar/usar o encoder com (line_bytes_final, cfg) e a resolucao coerente
   no header PJL **e** nos comandos PCL (ver "Coerencia PJL/PCL").
7. Alimentar raster_final ao encoder (process_chunk por linha de line_bytes_final).
```

### Cuidados de arquitetura

- **`begin_stream()` precisa da resolução já decidida.** Como hoje o header é
  emitido uma vez na primeira página, e a decisão de resolução é **por página**,
  há uma tensão: o PJL JOB header (com `RESOLUTION`) é global ao job, mas o
  downscale é por página. Decisão de implementação recomendada (ver "Ponto
  pendente 1"): a primeira página define a resolução do header do job; páginas
  seguintes que precisem de resolução diferente forçam um **checkpoint** (reusar
  o mecanismo `pages_per_job` / `end_stream()` + novo `begin_stream()`) para
  reabrir o PJL JOB com a nova `RESOLUTION`. Misturar 300 e 600 dentro do mesmo
  PJL JOB sem reabrir o header é incoerente.

- **A interface do encoder pode permanecer.** `BrotherBlockEncoder` continua
  recebendo `line_bytes` e `JobConfig` no construtor; a diferença é que o filtro
  passa `line_bytes` da página decimada e `cfg.resolution = 300`. Nenhuma
  refatoração de `process_chunk` é necessária para o caminho feliz.

---

## Coerência PJL/PCL a 300 dpi (GAP CRÍTICO IDENTIFICADO)

`BrotherBlockEncoder::begin_stream()` (`BrotherBlockEncoder.cpp`):

- O **PJL** já é resolução-aware: a linha 79-82 emite
  `@PJL SET RESOLUTION = <config_.resolution ou 600>`. Passar `cfg.resolution =
  300` produz `@PJL SET RESOLUTION = 300`. Coberto pelo teste existente
  `EmitsResolution300` (`test_brother_block_encoder.cpp:136-142`).

- **PROBLEMA:** os comandos **PCL** são **hardcoded para 600** (linhas 156-157):

  ```cpp
  s += "\x1B&u600D";   // unit of measure 600 dpi
  s += "\x1B*t600R";   // raster resolution 600
  ```

  Se cairmos para 300 dpi, o PJL dirá `RESOLUTION = 300` mas o PCL ainda dirá
  `&u600D` / `*t600R`. Isso é **incoerente** e o firmware provavelmente vai
  renderizar errado (escala/posição) ou ignorar. Para o downscale funcionar, esses
  dois comandos precisam virar resolução-aware:

  ```
  resolucao == 300:  "\x1B&u300D"  +  "\x1B*t300R"
  resolucao == 600:  "\x1B&u600D"  +  "\x1B*t600R"   (inalterado, golden preservado)
  ```

  **Esta é uma mudança obrigatória no encoder, não opcional.** Sem ela o downscale
  produz lixo. A mudança deve ser condicionada a `config_.resolution` e o default
  (sem config / 600) deve emitir EXATAMENTE os bytes atuais para não regredir o
  golden.

- **Dimensões:** o raster decimado tem `width/2`, `height/2` e
  `bytes_per_line = ceil((width/2)/8)`. O encoder usa `line_bytes_` para fatiar as
  linhas; passar o `line_bytes` decimado é suficiente. Verificar se algum comando
  PCL adicional codifica largura/altura em dots (no setup atual `\x1B&l26a6d1E`
  parece fixar formato A4 por código de papel, não por contagem de dots, então
  tende a ser independente de resolução; **confirmar em teste hardware-in-the-loop**).

- **Suporte do encoder a 300 dpi:** já existe cobertura parcial. O teste
  `EmitsResolution300` confirma o PJL. Falta o teste PCL 300 (`&u300D` / `*t300R`),
  que entra no plano TDD abaixo.

---

## Estimativa de footprint sem encodar duas vezes

O limiar (~900 KB) é sobre o **footprint comprimido**, e a relação
black-ratio -> bytes comprimidos **não é linear** (depende de padrão espacial,
não só da contagem de pixels pretos: o Mode9 / RLE comprime melhor regiões
homogêneas que dithering ruidoso).

Opções:

- **(a) Black-pixel ratio x heurística.** Conta pixels pretos no buffer, aplica um
  fator. Barato (uma passada de popcount). Impreciso perto do limiar, justamente
  onde a decisão importa.
- **(b) Encode-to-memory e medir bytes reais.** Roda o `BrotherBlockEncoder` (ou
  só o `Mode9Codec`) sobre a página em memória, mede o tamanho real do stream.
  Exato (é o número que de fato vai para a impressora). Custa CPU de um encode
  extra. Mas o resultado pode ser **reaproveitado**: se ficou abaixo do limiar,
  já temos o stream 600 dpi pronto para escrever (zero re-encode).
- **(c) Híbrido.** Peneira barata por ratio para casos óbvios (ratio muito baixo ->
  600 direto; ratio muito alto -> 300 direto), encode-to-memory só na faixa de
  incerteza.

**Recomendação: (b) com reaproveitamento, evoluível para (c) se o custo de CPU
incomodar.** Racional:

1. O limiar é exato sobre bytes comprimidos; só (b) mede o número certo.
2. O custo é UM encode 600 dpi. Se passar (caso comum, página esparsa), o stream
   já está pronto e é escrito direto, sem segundo encode. **Não há double-encode no
   caminho feliz.**
3. Double-encode só ocorre na página densa (encoda 600 -> mede > 900 KB ->
   descarta -> decima 2x2 -> encoda 300). Mas o encode a 300 dpi é sobre 1/4 dos
   pixels (rápido), e essa página seria custosa de qualquer jeito.
4. Como otimização posterior, (c) corta o encode 600 das páginas obviamente densas
   (ratio altíssimo): decima e encoda direto a 300. Tratar como melhoria, não
   pré-requisito.

Atenção de engenharia: encode-to-memory exige que o `BrotherBlockEncoder` consiga
produzir o stream completo de UMA página em um buffer (begin/process/end) sem
escrever em stdout. O método `encode(const PrintJob&)` já faz begin+process+end em
um vetor; pode servir de base, ou expor um caminho "encode página em memória".

---

## Algoritmo de decimação 2x2 OR (bit-level)

Raster 1bpp, **bits MSB-first** dentro de cada byte (bit 7 = pixel mais à
esquerda), `src_bpl` bytes por linha (origem 600 dpi), largura `W` pixels, altura
`H` linhas.

Saída: `dst_W = ceil(W/2)`, `dst_H = floor(H/2)`, `dst_bpl = ceil(dst_W/8)`.

Para cada par de linhas de origem `(2i, 2i+1)`, combinar primeiro as duas linhas
inteiras por OR byte-a-byte (resolve a vizinhança vertical), depois reduzir as
colunas combinando bits `2j` e `2j+1` por OR (vizinhança horizontal).

```
// merged = OR vertical das duas linhas de origem (src_bpl bytes)
for i in 0 .. dst_H-1:
    src0 = src + (2*i)   * src_bpl
    src1 = src + (2*i+1) * src_bpl        // se 2*i+1 >= H, tratar src1 como zeros
    for b in 0 .. src_bpl-1:
        merged[b] = src0[b] | src1[b]

    // reduzir horizontal: para cada pixel de destino j, OR dos bits 2j e 2j+1
    for j in 0 .. dst_W-1:
        left_bit  = get_bit(merged, 2*j)        // MSB-first
        right_bit = (2*j+1 < W) ? get_bit(merged, 2*j+1) : 0
        out_bit   = left_bit | right_bit
        set_bit(dst_line, j, out_bit)           // MSB-first

    copiar dst_line (dst_bpl bytes) para a saida

get_bit(buf, idx):  return (buf[idx >> 3] >> (7 - (idx & 7))) & 1
set_bit(buf, idx, v): if v: buf[idx>>3] |=  (1 << (7-(idx&7)))
                      else: buf[idx>>3] &= ~(1 << (7-(idx&7)))
```

Notas:

- **Altura ímpar:** `H` ímpar deixa a última linha de origem órfã. Decisão
  recomendada: `dst_H = floor(H/2)` e descartar a última linha (perda de 1/600 pol
  no rodapé, irrelevante). Alternativa: `ceil` com a última linha sozinha (sem par,
  OR só consigo mesma). Escolher floor por simplicidade; documentar.
- **Largura ímpar:** o último pixel de destino faz OR de `2j` com um `2j+1` fora de
  `W` (tratado como 0). Coberto pelo guard `2*j+1 < W`.
- **Performance:** otimização possível via lookup table de 256 entradas
  (byte -> nibble decimado) para a redução horizontal, mas a versão bit-a-bit é
  suficiente e mais auditável. Otimizar só sob evidência (medir).
- **Polaridade:** confirmar que no PWG raster do pipeline 1 = preto (toner) ou 1 =
  branco. O OR assume **1 = preto** (qualquer preto -> preto). Se a convenção for
  invertida (1 = branco), o kernel correto é **AND** dos bits. **Validar contra
  `tests/fixtures/golden/hello_raster.bit` / fixture densa antes de fechar.**
  (Ver Ponto pendente 2.)

---

## Não-regressão do golden (invariância 600 dpi)

O guard `if (footprint_estimado > 900 KB)` garante que página esparsa
(ex.: `hello`, footprint ~11 KB) **nunca** entra no caminho de decimação:

- `footprint <= limiar` -> resolução 600, raster intacto, `line_bytes` intacto,
  PCL `&u600D` / `*t600R` intactos -> stream **byte-exato** idêntico ao atual.
- O contrato byte-exato é ancorado em `tests/fixtures/golden/hello.prn` (input
  `tests/fixtures/golden/hello_raster.bit`).

Invariante a testar explicitamente: **para qualquer entrada com footprint <=
limiar, o output do filtro é bit-a-bit idêntico ao output da versão pré-downscale.**
Esse teste protege contra regressões introduzidas pela refatoração de
buffer-then-decide (ex.: bug ao reconstruir o stream a partir do buffer da página).

---

## Plano de teste (TDD red/green/refactor)

### Unitários da decimação 2x2 OR (`tests/unit/`)

1. **Bloco 2x2 todo branco -> 1 pixel branco.**
2. **Bloco 2x2 com 1 pixel preto (cada uma das 4 posições) -> 1 pixel preto.**
   (4 casos, valida o "qualquer preto -> preto".)
3. **Padrão xadrez 600 dpi -> tudo preto a 300 dpi** (cada bloco tem 2 pretos).
4. **Linha fina horizontal de 1px (serifa) -> preservada** (não some).
5. **Largura ímpar:** `W` ímpar, valida `dst_W = ceil(W/2)` e o pixel de borda.
6. **Altura ímpar:** `H` ímpar, valida `dst_H = floor(H/2)` (última linha
   descartada).
7. **Dimensões/bpl de saída** corretos para casos representativos (A4 600 ->
   A4 300).

### Estimador de footprint

8. **Página esparsa conhecida -> footprint < limiar** (usa `hello_raster.bit`,
   esperado ~11 KB).
9. **Página densa fixture nova -> footprint > limiar** (criar fixture densa, ex.
   recorte denso de CRM.pdf rasterizado a 600 dpi).
10. **Reaproveitamento:** quando footprint <= limiar, o stream medido em memória é
    o stream final escrito (sem segundo encode).

### Limiar / decisão

11. **Ratio baixo -> bypass (600 dpi):** filtro emite `RESOLUTION = 600`, `&u600D`,
    `*t600R`, dimensões originais.
12. **Ratio alto -> 300 dpi:** filtro emite `RESOLUTION = 300`, `&u300D`, `*t300R`,
    dimensões decimadas, e loga `fallback 600->300 dpi ...` no stderr.

### Coerência PCL 300 dpi (encoder)

13. **`begin_stream` com `cfg.resolution = 300` emite `\x1B&u300D` e `\x1B*t300R`**
    (novo; hoje hardcoded 600).
14. **`begin_stream` sem config / com 600 emite EXATAMENTE os bytes atuais**
    (`&u600D`, `*t600R`): protege golden.

### Invariância golden

15. **Output byte-exato:** para input `hello_raster.bit`, o stream final é
    idêntico a `golden/hello.prn` (path 600 dpi inalterado).

### Hardware-in-the-loop (validação física, MEM.5)

16. **CRM.pdf imprime fisicamente a 300 dpi sem `MEMORY FULL`** (verificar via
    `PAGECOUNT++` no backchannel + folha física legível).
17. **Página esparsa continua imprimindo a 600 dpi** (regressão física).
18. **Polaridade visual correta** (texto preto sobre branco, não invertido):
    valida a escolha OR vs AND empiricamente.

### Ordem de execução (decisão CTO)

MEM.3.2 (erro honesto / leitura de `CODE=30016` via libusb EP 0x82) entra **antes**
como **oráculo de validação**: ele detecta se uma página ainda estourou, dando
sinal claro de que o downscale (ou o limiar) precisa ajuste. O downscale (MEM.3.1)
é desenvolvido contra esse oráculo.

---

## Consequências

### Positivas

- Página densa que hoje **não imprime** (MEMORY FULL) passa a imprimir a 300 dpi.
  Supera o próprio driver oficial Brother nesse cenário.
- Página esparsa mantém 600 dpi byte-exato (zero regressão de qualidade no caso
  comum).
- Decisão por página, automática, sem ação do usuário.
- Transparência: o fallback fica rastreável no log do CUPS (e opcionalmente na GUI).
- Custo de host trivial; nenhuma mudança na cadeia CUPS / PPD obrigatória.

### Negativas / aceitas como custo

- **Perda de qualidade real** na página densa (300 dpi). Aceito: a alternativa é
  não imprimir.
- **Buffer de página inteira (~4 MB/página)** no host: quebra o streaming
  linha-a-linha atual. Aceito (host tem RAM de sobra).
- **CPU extra:** encode-to-memory para medir o footprint; double-encode na página
  densa (encoda 600, descarta, encoda 300). Mitigável com a peneira por ratio
  (opção c) se incomodar.
- **Lossy "engorda" leve** do traço (característica do OR). Aceito; preferível a
  perder traço (AND/subsample).
- **Mudança obrigatória no encoder** (PCL `&u`/`*t` resolução-aware). Risco
  controlado pelo teste 14 (golden 600 intacto).

### Riscos / pontos de atenção

1. **Coerência PJL/PCL:** se o `&u`/`*t` não for atualizado junto com o PJL
   `RESOLUTION`, o 300 dpi sai errado. **Mitigado:** testes 13/14 + validação
   física 18.
2. **Polaridade do bit (1=preto vs 1=branco):** define OR vs AND. **Mitigado:**
   validar contra fixture/golden antes de fechar + teste físico 18.
3. **Resolução mista no mesmo job** (página 1 esparsa 600, página 2 densa 300):
   exige reabrir o PJL JOB header (checkpoint). **Mitigado:** reusar mecanismo
   `pages_per_job` / `end_stream`+`begin_stream`. Ver Ponto pendente 1.
4. **Calibração do limiar (~900 KB):** valor inicial; pode precisar ajuste fino
   com a fixture densa real + medições físicas. A rede de segurança (MEM.3.2)
   cobre erro de calibração para mais.

### Interação com MEM.3.2 (rede de segurança)

O limiar agressivo (~900 KB) assume que páginas-limite raras ainda podem estourar
mesmo a 300 dpi (página extrema, ou erro de calibração). MEM.3.2 (leitura de
`USTATUS` / `CODE=30016` via libusb e reporte de falha honesta ao CUPS) é a rede
que captura esse caso: em vez de descartar silenciosamente, reporta MEMORY FULL com
log claro. As duas tarefas são complementares; MEM.3.2 também serve de oráculo
durante o desenvolvimento de MEM.3.1.

---

## Reversibilidade

**Two-way door.** A decimação in-filter é localizada em `rastertobrother.cpp` +
uma mudança contida no `begin_stream` do encoder. Pode ser desligada por flag
(ex.: env `BR_DOWNSCALE=off`), ajustada no kernel (OR -> majority) ou no limiar
sem tocar arquitetura, PPD ou cadeia CUPS. O contrato externo (PWG raster in,
stream Brother out) não muda.

---

## Pontos pendentes de decisão (antes da implementação)

1. **Resolução mista no mesmo job:** confirmar a estratégia de header. Recomendado:
   primeira página define a `RESOLUTION` do PJL JOB; página subsequente que exija
   resolução diferente força checkpoint (reabre PJL JOB). Alternativa mais simples
   (e talvez suficiente para o uso real): **decidir a resolução uma vez por job**
   (se qualquer página exceder o limiar, o job inteiro vai a 300 dpi): evita header
   misto, custa qualidade nas páginas esparsas de um job majoritariamente denso.
   **Decisão de petrus/CTO necessária.**
2. **Polaridade do bit (1=preto ou 1=branco) no PWG raster do pipeline:** define se
   o kernel é OR (1=preto) ou AND (1=branco). Verificável empiricamente contra as
   fixtures; **confirmar antes de codar o kernel.**
3. **Estratégia de estimativa:** confirmar (b) encode-to-memory com reaproveitamento
   como ponto de partida (recomendado), deixando (c) híbrido como otimização futura.
4. **Notificação GUI:** confirmar se entra já nesta tarefa ou fica como follow-up
   (o log no CUPS stderr é o mínimo obrigatório; a GUI é "opcional" no escopo
   decidido).
