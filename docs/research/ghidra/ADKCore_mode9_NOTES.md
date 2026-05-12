# ADKCore.dll Mode 9 decompile via Ghidra — INADEQUADO

Execução em 2026-05-12 com Ghidra 12.0.4 + pyghidra. Tempo total **21 min 12 s** (1272 s) para análise headless + decompile.

## Resultado

Output: [`ADKCore_mode9.txt`](ADKCore_mode9.txt) (8 KB, 3 funções).

**Qualidade**: inutilizável. Ghidra processou `ADKCore.dll` como PE32 i386 **native**, mas a DLL é .NET CIL (Common Intermediate Language). Resultado:

```
/* WARNING: Control flow encountered bad instruction data */
/* WARNING: Instruction at (ram,0x100122b7) overlaps instruction at (ram,0x100122b5) */
/* .NET CLR Managed Code */
void __fastcall CompressMode9_1030(uint sourceBuffer,uint *seedBuffer) {
  uVar13 = in_EAX | 0xc7d6f04;
  ...
  // pseudocódigo sem sentido, instruções sobrepostas, undefined types
}
```

Ghidra reconhece o marker `/* .NET CLR Managed Code */` mas não tem decompiler de CIL nativo. Disassembla os opcodes managed como se fossem x86, daí o "garbage".

## Conclusão

**Ghidra é a ferramenta errada para .NET assemblies.** Para decompile útil precisa:

1. **`ilspycmd`** (via dotnet tool — `dotnet tool install -g ilspycmd`).
2. **`dnSpy`** (GUI Windows, único; via wine).
3. **`dotPeek`** (JetBrains, gratuito mas só Windows).
4. **`dnlib`** (Python, parser CIL — alternativa programática).
5. **`pycdc` ou similar Python** — apenas para Python compiled, não .NET.

## Approach validado pelo projeto

Para `ADKCore.dll::Brooklyn.DataBuilder.BrMode1030Compression`:

- Decompilação manual do IL via inspeção de strings/structure: já feita em [`mode9_decompiled.md`](../mode9_decompiled.md) (371 linhas, pseudo-código C++ pronto).
- Implementação própria reusando o pseudo-código: `src/infra/encoders/Mode9Codec.{hpp,cpp}` no projeto.
- **Validação byte-a-byte vs captura USB do driver oficial Brother** (`tests/fixtures/usb/brother_official_print.bin`): confirmou que nossa implementação é equivalente funcionalmente.

Logo, **decompilação adicional via Ghidra é redundante** — não acrescenta nada além do que já temos via validação USB.

## Próximos passos para .NET decompile completo (se quisermos, futura sprint)

1. Instalar dotnet runtime (não tem agora).
2. `dotnet tool install --global ilspycmd`.
3. `ilspycmd ADKCore.dll -o decompiled/ --languageversion CSharp9`.
4. Comparar saída com `mode9_decompiled.md` para validação cruzada.

Não bloqueia release ou features atuais. ADKCore decompile fica como item de investigação futura sem ROI imediato.

## Tempo gasto e custo

- Download Ghidra 12.0.4 + JDK 21: ~3 min.
- Setup pyghidra: ~1 min.
- Análise + decompile CryptoUtil.dll (native i386): ~2 min total para 6 exports + 9 internals + dump bytes constantes. **Útil**.
- Análise + decompile Crypto.dll (native i386 wrapper): ~1 min. **Útil**.
- Análise + decompile BRAdmin.UsbNative.dll (native i386): ~1 min. **Útil**.
- Análise + decompile ADKCore.dll (.NET CIL): **21 min, output inutilizável**. Aprendizado: skip .NET via Ghidra.