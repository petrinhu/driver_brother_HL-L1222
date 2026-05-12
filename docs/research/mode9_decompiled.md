# PCL Compression Mode 9 / Brother BrMode1030 — Spec byte-exata

> Decompilação manual do IL de `Brooklyn.DataBuilder.BrMode1030Compression`
> em `ADKCore.dll` (Brother App Dev Kit). Métodos:
> - `CompressMode9_1030(source, seed, compData)` — encoder principal
> - `CheckOptionalByte(com, off, cnt, &comC)` — codifica overflow de offset/count
> - `SetCommand(com, dst, idx, count)` — copia bytes (`memcpy`)

## 1. Conceito

Compressão **delta-row** linha-a-linha. Cada chamada do encoder pega:

- `sourceBuffer` — linha N (atual)
- `seedBuffer`   — linha N-1 (anterior; null/zeros para a primeira linha)
- output: `compData.DestinationBuffer` (linha N comprimida)

Encoder substitui só os bytes que **diferem** do seed. Reduz volume
significativamente em rasters com muita continuidade vertical (texto,
páginas em branco, regiões sólidas).

## 2. Layout do output (DestinationBuffer)

```
+----------+-----------+-----------+ ... +-----------+
| count    | command_1 | command_2 |     | command_K |
+----------+-----------+-----------+ ... +-----------+
  byte 0     vary        vary             vary
```

- `count` (1 byte, posição 0): número total de comandos. Encoder aborta
  geração quando atinge `0xFD` (253). Valores acima são reservados.
- Cada comando codifica uma operação de delta sobre o seed.

## 3. Anatomia de um comando

```
+---------------+-------------------+------------------+--------------+
| control_byte  | offset_overflow*  | count_overflow*  | data_bytes   |
+---------------+-------------------+------------------+--------------+
   1 byte         0..N bytes          0..N bytes        count bytes
```

### 3.1 Control byte

```
bit:  7  6  5  4  3  2  1  0
      |  └─ off ─┘  └─ cnt ─┘   ← REPLACE (bit 7 = 1)
      |
      |  └── off ───┘  └ cnt ┘  ← INSERT  (bit 7 = 0)
```

Dois modos:

| Modo | bit 7 | offset bits | count bits | offset inline | count inline | encoding |
| :--- | :---: | :---: | :---: | :---: | :---: | :--- |
| REPLACE | 1 | 6..5 (3 bits) | 4..0 (5 bits) | 0..3 | 2..32 | `0x80 \| (off<<5) \| ((cnt-2)&0x1F)` |
| INSERT | 0 | 6..3 (4 bits) | 2..0 (3 bits) | 0..15 | 1..8 | `0x00 \| (off<<3) \| ((cnt-1)&0x07)` |

Limites máximos inline (sem overflow):
- REPLACE: offset ≤ 3, count ≤ 32 (2 + 30 → `1.11_11111`).
- INSERT:  offset ≤ 15, count ≤ 8 (1 + 7 → `0.1111_111`).

### 3.2 Offset overflow

Se `offset > limite_inline`:

**REPLACE** (limite = 3):
- `control_byte |= 0x60` (offset bits = 3, sentinela "overflow")
- `working_off = offset - 3`
- enquanto `working_off >= 0xFF`: emit byte `0xFF`; `working_off -= 0xFF`
- emit byte `(uint8)working_off`

Se `offset == 3` (caso de borda): `control_byte |= 0x60` + emit `0x00`.

**INSERT** (limite = 15):
- `control_byte |= 0x78` (offset bits = 15)
- `working_off = offset - 15`
- enquanto `working_off >= 0xFF`: emit `0xFF`; `working_off -= 0xFF`
- emit `(uint8)working_off`

Se `offset == 15`: `control_byte |= 0x78` + emit `0x00`.

### 3.3 Count overflow

Encoder subtrai mínimo antes de codificar (REPLACE: -2; INSERT: -1).

**REPLACE** (limite encoded = 31):
- `working_cnt = count - 2`
- se `working_cnt > 31`: `control_byte |= 0x1F`; `working_cnt -= 31`;
  emit `0xFF` enquanto `>= 0xFF`; emit `(uint8)working_cnt`
- se `working_cnt == 31`: `control_byte |= 0x1F`; emit `0x00`
- se `working_cnt < 31`: `control_byte |= working_cnt`

**INSERT** (limite encoded = 7):
- `working_cnt = count - 1`
- mesma lógica com 0x07/0xFF.

### 3.4 Data bytes

Bytes literais que vão depois dos overflow bytes.

- **REPLACE**: copy `count` bytes do `sourceBuffer` posição corrente.
  Estes substituem o mesmo trecho do seed.
- **INSERT**: copy `count` bytes do `sourceBuffer` (literal). Equivalente
  a "novo conteúdo não derivado do seed".

## 4. Heurística do encoder

```c
void CompressMode9_1030(byte* source, byte* seed, Mode9Data* d) {
    int srcLen = d->SourceLength;
    int seedLen = d->SeedLength;
    byte* com = d->Buffer;       // working command buffer

    // 1. Pad seed com zeros se mais curto
    if (seedLen < srcLen) {
        for (int i = seedLen; i < srcLen; ++i)
            d->DestinationBuffer[d->SeedIndex + i] = 0;
    }

    d->DestinationLength = 0;
    int dstIdx = 0;

    // 2. count byte = 0 (reserva posição)
    d->DestinationBuffer[0] = 0;
    d->DestinationLength = 1;
    dstIdx = 1;

    // 3. Emit primeiro comando (REPLACE off=0, cnt=3 sentinela)
    int off = 0, cnt = 3;
    com[0] = 0x80;
    uint16 comC;
    CheckOptionalByte(com, off, cnt, &comC);
    com[comC++] = 0;  // terminator
    SetCommand(com, d->DestinationBuffer, dstIdx, comC);
    d->DestinationBuffer[0]++;
    d->DestinationLength += comC;
    dstIdx += comC;

    // 4. Main loop
    int firstByte = 1;
    int sourceIdx = 0;

    while (sourceIdx < srcLen) {
        if (d->DestinationBuffer[0] >= 0xFD) {
            // count limit reached; abort. Se firstByte ainda 1, marca length=0.
            if (firstByte) d->DestinationLength = 0;
            return;
        }

        // 4a. Encontrar run de bytes IDÊNTICOS (source == seed) → vira "offset"
        off = 0;
        while (sourceIdx < srcLen
               && source[sourceIdx + d->SourceIndex] == seed[sourceIdx + d->SeedIndex]) {
            off++;
            sourceIdx++;
        }
        if (sourceIdx >= srcLen) return;  // tudo igual; nada a fazer

        firstByte = 0;

        // 4b. Encontrar run de bytes DIFERENTES → vira "count" do REPLACE
        cnt = 0;
        int probe = sourceIdx;
        while (probe < srcLen
               && source[probe + d->SourceIndex] != seed[probe + d->SeedIndex]) {
            cnt++;
            probe++;
        }

        // 4c. Otimização: se cnt >= 3 e bytes do source repetem (run-of-3)
        // dentro do run, emite INSERT compacto.
        if (cnt >= 3) {
            int p = sourceIdx;
            while (p + 2 < sourceIdx + cnt
                   && source[p + d->SourceIndex] == source[p+1 + d->SourceIndex]
                   && source[p+1 + d->SourceIndex] == source[p+2 + d->SourceIndex]) {
                int repeatLen = 2;
                int q = p + 2;
                while (q < srcLen && source[q + d->SourceIndex] == source[q-1 + d->SourceIndex]) {
                    repeatLen++;
                    q++;
                }
                // Emit INSERT (off=0 from current, cnt=repeatLen)
                com[0] = 0;
                CheckOptionalByte(com, 0, repeatLen, &comC);
                com[comC++] = source[p + d->SourceIndex - 1];  // byte literal
                SetCommand(com, d->DestinationBuffer, dstIdx, comC);
                d->DestinationBuffer[0]++;
                d->DestinationLength += comC;
                dstIdx += comC;
                if (d->DestinationBuffer[0] >= 0xFD) {
                    cnt = q - sourceIdx;
                    goto finalize;
                }
                p = q;
            }
        }

        // 4d. Emit REPLACE com (off, cnt) + bytes diferentes do source
        com[0] = 0x80;
        CheckOptionalByte(com, off, cnt, &comC);
        for (int k = 0; k < cnt; ++k)
            com[comC++] = source[sourceIdx + k + d->SourceIndex];
        SetCommand(com, d->DestinationBuffer, dstIdx, comC);
        d->DestinationBuffer[0]++;
        d->DestinationLength += comC;
        dstIdx += comC;

finalize:
        sourceIdx += cnt;
    }
}
```

## 5. Helpers

### 5.1 `CheckOptionalByte(com, off, cnt, &comC)`

Encoda offset+count no `com[0]` e bytes opcionais a partir de `com[1]`.
`comC` saída = total de bytes usados (control byte + overflow bytes).

```c
void CheckOptionalByte(byte* com, int off, int cnt, uint16* comC) {
    *comC = 1;  // control byte sempre

    if (com[0] == 0x80) {
        // ===== REPLACE =====

        // Offset (3 bits, max inline = 3)
        if (off < 3) {
            com[0] |= (off << 5);
        } else if (off == 3) {
            com[0] |= 0x60;
            com[(*comC)++] = 0;
        } else {
            // off > 3: emit overflow
            com[0] |= 0x60;
            int o = off - 3;
            while (o >= 0xFF) {
                com[(*comC)++] = 0xFF;
                o -= 0xFF;
            }
            com[(*comC)++] = (uint8)o;
        }

        // Count (5 bits, encoded = cnt - 2, max inline = 31)
        cnt -= 2;
        if (cnt < 31) {
            com[0] |= cnt;
        } else if (cnt == 31) {
            com[0] |= 31;
            com[(*comC)++] = 0;
        } else {
            com[0] |= 31;
            int c = cnt - 31;
            while (c >= 0xFF) {
                com[(*comC)++] = 0xFF;
                c -= 0xFF;
            }
            com[(*comC)++] = (uint8)c;
        }

    } else {
        // ===== INSERT =====

        // Offset (4 bits, max inline = 15)
        if (off < 15) {
            com[0] |= (off << 3);
        } else if (off == 15) {
            com[0] |= 120;  // 15 << 3
            com[(*comC)++] = 0;
        } else {
            com[0] |= 120;
            int o = off - 15;
            while (o >= 0xFF) {
                com[(*comC)++] = 0xFF;
                o -= 0xFF;
            }
            com[(*comC)++] = (uint8)o;
        }

        // Count (3 bits, encoded = cnt - 1, max inline = 7)
        cnt -= 1;
        if (cnt < 7) {
            com[0] |= cnt;
        } else if (cnt == 7) {
            com[0] |= 7;
            com[(*comC)++] = 0;
        } else {
            com[0] |= 7;
            int c = cnt - 7;
            while (c >= 0xFF) {
                com[(*comC)++] = 0xFF;
                c -= 0xFF;
            }
            com[(*comC)++] = (uint8)c;
        }
    }
}
```

### 5.2 `SetCommand(com, dst, idx, count)` — memcpy

```c
void SetCommand(byte* com, byte* dst, int idx, uint16 count) {
    for (int i = 0; i < count; ++i)
        dst[idx + i] = com[i];
}
```

## 6. Constantes mágicas

| Constante | Valor | Significado |
| :--- | :---: | :--- |
| `CMD_REPLACE` | `0x80` | bit 7 = 1 |
| `CMD_INSERT` | `0x00` | bit 7 = 0 |
| `OFF_SHIFT_REPLACE` | `5` | bits do offset em REPLACE |
| `OFF_SHIFT_INSERT` | `3` | bits do offset em INSERT |
| `OFF_MAX_INLINE_REPLACE` | `3` | offsets > 3 vão pra overflow |
| `OFF_MAX_INLINE_INSERT` | `15` | offsets > 15 vão pra overflow |
| `OFF_OVERFLOW_FILL_REPLACE` | `0x60` | offset bits = 3 (sentinela) |
| `OFF_OVERFLOW_FILL_INSERT` | `120` (`0x78`) | offset bits = 15 |
| `CNT_BIAS_REPLACE` | `2` | min count em REPLACE |
| `CNT_BIAS_INSERT` | `1` | min count em INSERT |
| `CNT_MAX_INLINE_REPLACE` | `31` | encoded ≤ 31 inline |
| `CNT_MAX_INLINE_INSERT` | `7` | encoded ≤ 7 inline |
| `OVERFLOW_CHUNK` | `0xFF` | byte sentinela em overflow |
| `MAX_COMMANDS_PER_LINE` | `0xFD` | 253; encoder aborta acima |

## 7. Implementação esperada (E13.2)

```cpp
// src/infra/encoders/Mode9Encoder.hpp
class Mode9Encoder : public IPrinterEncoder {
public:
    [[nodiscard]] std::vector<uint8_t> encode(const PrintJob& job) override;
    [[nodiscard]] std::vector<uint8_t> begin_stream() override;
    [[nodiscard]] std::vector<uint8_t> process_chunk(const std::vector<uint8_t>& chunk) override;
    [[nodiscard]] std::vector<uint8_t> end_stream() override;
private:
    void compress_line(std::span<const uint8_t> source,
                       std::span<const uint8_t> seed,
                       std::vector<uint8_t>& out) const;
    void check_optional_byte(uint8_t* com, int off, int cnt, uint16_t* comC) const;

    std::vector<uint8_t> last_line_;   // seed para próxima linha
    size_t bytes_per_line_;
};
```

## 8. Validação

Sem fixtures USB reais (E17), validação possível:

1. **Roundtrip**: implementar decoder Mode 9 (inverso) e checar
   `decode(encode(line, seed), seed) == line` para múltiplos casos
   sintéticos: linha vazia, sólido preto, sólido branco, alternado,
   gradiente, ruído.
2. **Compatibilidade com `BrotherL1222Encoder` RLE atual**: comparar
   tamanhos de output para mesma entrada — esperar redução 15-30% típica.
3. **Confirmar contra impressora real** (E17.2): só com hardware
   plugado + capturador `usbmon`.

## 9. Referências

- IL fonte (path histórico, pasta removida em 2026-05-12): `exemplos/win/firmware_novo/Y23E_C1_U-inst-C1.EXE`
  → `setup/Install/ADKCore.dll`
  → classe `Brooklyn.DataBuilder.BrMode1030Compression`
  → reimplementado em `src/infra/encoders/Mode9Codec.{hpp,cpp}`
- HP Adaptive Compression Mode 9 (Bilbo de PCL5 / spec genérica) é
  similar mas Brother usa essa variante customizada (1030).
