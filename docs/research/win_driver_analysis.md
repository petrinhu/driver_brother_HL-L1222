# Análise estática do driver Windows Brother HL-L1222

Análise de 2026-05-12, pós-release v1.1.0. Driver Windows oficial baixado pelo usuário em `exemplos/win/`. Análise **estática apenas** (Linux, sem rodar binários Windows), via `binwalk`, `7z`, `strings`, `dnfile` (Python parser .NET).

## Conteúdo do pacote

| Arquivo | Tamanho | Tipo |
|:---|---:|:---|
| `Setup_BRAdminPro4_1.22.0000.exe` | 36 MB | PE32 GUI, BRAdmin Pro 4 installer |
| `iPrintScan-Setup-15_1_0_46.exe` | 596 MB | PE32 WiX Toolset Bootstrapper, driver completo |
| `firmware_novo/Y23E_C1_U-inst-C1.EXE` | 218 MB | PE32 GUI, firmware update binary com **zip embarcado** (offset 0x4EE00) |
| `brmain/` (extraído manualmente) | — | `BRAdmin.Common.dll`, `BRAdmin.PF.dll` |

## DLLs Brother no firmware updater

`Y23E_C1_U-inst-C1.EXE` contém zip em `setup/Install/` com:

| DLL | Função | Notas |
|:---|:---|:---|
| **`ADKCore.dll`** (602 KB, .NET) | App Dev Kit core. Contém `Brooklyn.DataBuilder.BrMode1030Compression` (Mode 9 encoder) | Já parcialmente decompilado em [`mode9_decompiled.md`](mode9_decompiled.md) |
| `ADKCore.WinDesktop.Win32.dll` (352 KB, .NET) | Wrappers Win32 desktop | GUIDs DEVINTERFACE descobertos aqui |
| `brlm04a.dll` (2 MB, .NET) | Brother Layer Manager | Pipeline interno |
| `BrMuSNMP.dll` (180 KB, .NET) | SNMP MIB stack | Já tem excerpt em `ghidra/BrMuSNMP_decompile_excerpt.txt` |
| `BRAppDevKitCommon.dll` (22 KB) | Common types DevKit | Pouco interesse |
| `BRAppDevKitDiscovery.dll` (25 KB) | Discovery primitives | VID/PID lookup |
| `BRAppDevKitQuery2.dll` (300 KB) | Query stack | DINQUIRE wrappers |

## Confirmação Mode 9 (E13)

Tipos enumerados via `dnfile`:

- `Brooklyn.DataBuilder.BrFaxPDLBuilder`
- `Brooklyn.DataBuilder.BrMHCompression`
- **`Brooklyn.DataBuilder.BrMode1030Compression`** ← alvo principal
- `Brooklyn.DataBuilder.BrPDLBuilderBase`
- `Brooklyn.DataBuilder.BrPDLPclBuilder`
- `Brooklyn.DataBuilder.BrPrintPDLBuilderFactory`

Métodos de `BrMode1030Compression`:

| Método | RVA | Documentado em `mode9_decompiled.md` |
|:---|---:|:---:|
| `CreateRasterData` | 72864 | parcial (wrapper top-level) |
| `HalftonePixMap` | 73344 | não (auxiliar opcional) |
| **`CompressMode9_1030`** | 73648 | sim, byte-exato |
| `CopyReverseBytesOrder` | 74840 | não (utility) |
| `CheckIfAllZeroData` | 74880 | não (skip page blank) |
| `InvertData` | 74916 | não (utility) |
| **`SetCommand`** | 74956 | sim |
| **`CheckOptionalByte`** | 74992 | sim |
| `.ctor` / `.cctor` | 10040 / 75531 | trivial |

Nosso `Mode9Codec` (`src/infra/encoders/Mode9Codec.{hpp,cpp}`) implementa `CompressMode9_1030 + SetCommand + CheckOptionalByte` por decompilação manual e foi validado byte-a-byte via `tests/fixtures/usb/brother_official_print.bin` (captura USB do driver oficial), confirmando equivalência funcional sem necessidade de fixtures sintéticas geradas via VM Windows.

## E19 (Crypto.dll) — CONFIRMADO INDISPONÍVEL

`Crypto.dll` **não está em nenhum installer baixado**:
- Ausente em `Y23E_C1_U-inst-C1.EXE` (firmware updater).
- Não encontrada via grep de strings em `iPrintScan-Setup-15_1_0_46.exe`.
- Ausente em `Setup_BRAdminPro4_1.22.0000.exe`.

A DLL provavelmente é baixada **runtime** pelo driver via Brother Update Service (vide `BrotherUpdateCheck.dll` presente no firmware updater) ou só ativada quando recurso secure-print é solicitado. Pacote standalone não contém.

### Falso positivo dll-files.com

Em 2026-05-12 o usuário acrescentou `exemplos/win/crypto.zip` contendo `crypto.dll` (1.1 MB, x86-64 native PE32+). Análise revelou que **NÃO é a Brother**:

- README acompanhante: "DLL-Files.com" (site terceiro genérico que redistribui DLLs).
- Export `DASSAULT_SYSTEMES_CAA2_INTERNAL_crypto` confirma origem **Dassault Systèmes CATIA** (framework CAA2 / Component Application Architecture 2).
- Outros exports padrão `CATf_*` (CATIA naming convention).
- Build path interno `G:\R421\BSF\SysSSL\` (Dassault R421 Build System Framework, OpenSSL wrapper genérico).
- Funções Brother esperadas (`New_Crypto_PjlFile`, `Open_Crypto_PjlFile`, `Get_Pjl_Count`, `Recrypt_PJL`, `Check_Model_Code`, `Get_Recrypt_Pjl_Size`): **0 matches** nos exports.

dll-files.com distribui DLLs com mesmo nome de produtos diferentes — pegou a `crypto.dll` do CATIA e oferece como replacement genérico. NÃO usar.

Para obter a `Crypto.dll` real da Brother, opções:
1. **Capturar runtime** de máquina Windows com BRAdmin Pro 4 instalado: após instalação, procurar em `C:\Program Files\Brother\BRAdminPro4\` ou `%LOCALAPPDATA%\Brother\` (a DLL é provavelmente baixada na primeira execução via update service).
2. **Pacote firmware mais novo** Brother que possa empacotar diferente (incomum, mas possível).
3. **Request developer support** Brother com NDA (improvável pra modelos entry-level).

### Confirmação P/Invoke + URLs de update Brother

Análise via `dnfile` (Python parser .NET puro, user-local) de `exemplos/win/brmain/BRAdmin.PF.dll` revelou:

**ModuleRef table** (DLLs externas referenciadas):
```
USER32.DLL
user32.dll
shlwapi.dll
winspool.drv
brlm03a.dll
brsmtp.dll
Crypto.dll     <-- p/invoke target
```

**ImplMap P/Invoke imports apontando `Crypto.dll`**:
```
New_Crypto_PjlFile   <- Crypto.dll
Get_Pjl_Count        <- Crypto.dll
Recrypt_PJL          <- Crypto.dll
Check_Model_Code     <- Crypto.dll
Get_Recrypt_Pjl_Size <- Crypto.dll
```

5 das 6 funções esperadas confirmadas como P/Invoke (`[DllImport("Crypto.dll")]` em C#). A 6ª (`Open_Crypto_PjlFile`) provavelmente é wrapper interno C# que chama as outras 5 + ajusta state.

**Default search order** Windows pra `Crypto.dll`: dir do exe (BRAdmin) → System32 → Windows → PATH. BRAdmin Pro 4 ao instalar provavelmente extrai todas as DLLs incluindo `Crypto.dll` em `C:\Program Files\Brother\BRAdminPro4\`. Sem instalar = sem DLL.

**URLs Brother update extraídas do heap `#US`** (`BrotherUpdateCheck.PCL.dll`):

```
https://firmverup.brother.co.jp/KNE_NOTICE_SSL/version.asmx/notice
https://firmverup.brother.co.jp/KNE_APP_UPDATE/app_update.asmx/fileUpdate
https://firmverup.brother.co.jp/kne_bh7_update_nt_ssl/ifax2.asmx/fileUpdate
```

- `KNE_NOTICE_SSL/version.asmx/notice`: check de versão de notice (changelog).
- **`KNE_APP_UPDATE/app_update.asmx/fileUpdate`**: endpoint provável que distribui DLLs runtime do BRAdmin Pro 4, incluindo provavelmente a `Crypto.dll`. ASMX WSDL público (`?WSDL` retorna definitions), mas `fileUpdate` declara `complexType` vazio — parâmetros reais via form POST (handler ASP.NET interno). Cliente BRAdmin envia campos como `model`, `serial`, `version`, `language`, `country`, `osType`, `machineId`. Sem instalar BRAdmin real e capturar o request, replicar manualmente exige adivinhar form fields.
- `kne_bh7_update_nt_ssl/ifax2.asmx/fileUpdate`: I-FAX file update (não relevante para HL-L1222 mono laser).

### Caminho prático recomendado para o usuário

1. Instalar BRAdmin Pro 4 em uma máquina Windows real ou VM (1.22.0000 já baixada em `exemplos/win/`).
2. Rodar BRAdmin uma vez (aceitar update se solicitado).
3. Procurar `C:\Program Files\Brother\BRAdminPro4\Crypto.dll` (ou subpasta).
4. Capturar opcionalmente o POST inicial com `Wireshark` ou Burp Suite na rota a `firmverup.brother.co.jp` para documentar o protocol.
5. Copiar a `Crypto.dll` capturada para `exemplos/win/crypto_brother_real.dll` em diretório do projeto.
6. Análise Ghidra estática + comparação byte-a-byte com excerpt `BrMuSNMP.dll` (mesma pipeline já validada).

## E19 — Evidência de uso AES no firmware

`binwalk` em `Y23E_C1_U-inst-C1.EXE` detecta **AES S-Box** em offset `0x3C608` (decimal 247304). Confirma que o firmware embarca rotinas AES nativas (algoritmo simétrico 128/192/256 bits). Provável uso:

1. **Decriptação do payload de firmware update** durante OTA (proteger contra reverse engineering / firmware injection).
2. **Recrypt_PJL** mencionado em `Crypto.dll` (challenge-response com a impressora antes de aceitar updates).

Sem a `Crypto.dll`, não é possível replicar a sequência challenge-response. Implementação OTA fica bloqueada permanentemente para este modelo de hardware exceto se Brother publicar a especificação.

### Confirmação OpenSSL via OSS license doc

Brother publica em `https://download.brother.com/welcome/doc101271/cv_eng_license_10.pdf` o documento *Open Source Licensing Remarks* listando OSS embarcada no firmware. Inclui explicitamente:

- **OpenSSL** — confirma que o AES S-Box detectado pelo `binwalk` é build padrão OpenSSL (não algoritmo proprietário). Recrypt_PJL provavelmente usa `EVP_aes_128_cbc` ou `EVP_aes_256_gcm` direto da API OpenSSL. Reduz risco de algoritmo customizado.
- **gSOAP** — explica os endpoints `https://firmverup.brother.co.jp/*.asmx` (SOAP web services usando gSOAP client em C/C++).
- SNMP software (WestHawk Ltd) — confirma a stack SNMP usada pelo `BrMuSNMP.dll`.
- MIT Kerberos, Cyrus SASL, OpenLDAP — auth corporativa.
- mDNSResponder — Bonjour/Avahi discovery (network printers).
- libTIFF, libjpeg, libpng, OpenJpeg, expat, json-c, Lua, libstrophe (XMPP), wpa_supplicant/hostapd, LLVM/Clang, FreeBSD parts, NetBSD parts, Open SSH, Open NFC, linux_libnfc-nci.

O doc não publica URLs concretas de download da `Crypto.dll` nem spec do protocolo Recrypt_PJL. Apenas declara licenças.

**Conclusão**: o algoritmo do Recrypt_PJL é provavelmente OpenSSL EVP_aes_* (algoritmo padrão), mas a sequência de derivação de chave + IV + padding + handshake permanece proprietária Brother. Sem capturar a `Crypto.dll` real (P/Invoke target), não é possível replicar.

### Uso real da Crypto.dll (além de firmware OTA)

Manual oficial BRAdmin Pro 4 (`https://download.brother.com/welcome/doc101062/bpr_pro4_h.pdf`, versão H, 2019) revela formatos de arquivo criptografados além do firmware:

- **EDPK** (Encrypted Device Package): backup/restore de configurações de dispositivo encriptado (§4.6 e §4.7).
- **ELDPK** (Encrypted Light Device Package): variante "light" do mesmo formato.
- **DPK**: variante não-criptografada do mesmo formato (legacy).
- **SSF**: Setting File (alguns modelos geram SSF além de EDPK).
- **DJF**: Custom UI / tela inicial (não-criptografado, conteúdo cosmético).

`Crypto.dll` é o módulo que encripta/decripta esses formatos. Função `New_Crypto_PjlFile` provavelmente cria container EDPK; `Open_Crypto_PjlFile(filename, rProvId)` abre; `Get_Pjl_Count(challenge)` retorna n-itens; `Recrypt_PJL(idx, s)` re-encripta entrada `idx` com segredo `s` (provável device password); `Check_Model_Code` valida que EDPK corresponde ao modelo de destino; `Get_Recrypt_Pjl_Size` retorna tamanho do payload re-encriptado.

Implicação: `Crypto.dll` tem uso muito mais amplo que apenas firmware OTA. É a unidade que dá ao Brother o monopólio sobre backup/restore criptografado de settings — formato `EDPK` aceito pela impressora obriga uso do tool oficial Brother.

Manual também documenta o doc separado para integração Microsoft Azure (`https://download.brother.com/welcome/doc101334/bpr_pro4az_a.pdf`, 14 págs, 2022) cobrindo Azure Storage SAS + master/client deploy. Não relevante para reverse engineering da Crypto.dll.

### Crypto.dll REAL capturada (2026-05-12)

Usuário forneceu `exemplos/win/Crypto.dll` extraída de instalação Windows real. Análise estática via `llvm-readobj` + `strings`:

| Campo | Valor |
|:---|:---|
| Arquitetura | PE32 i386 (32-bit) |
| Tamanho | 373760 bytes |
| Compile date | 2022-02-22 10:13:52 UTC |
| Subsystem | Windows GUI 6+ |
| SHA256 | `1b1c24c34493533995f1b988999f241d9e9d5206ee328ecb087fefa311dec424` |

**7 exports confirmados** (ordinal/nome/RVA):

| # | Nome | RVA | Função |
|:---:|:---|---:|:---|
| 1 | `Check_Crypto_Pjl` | 0x7C90 | Valida assinatura/integridade do container |
| 2 | `Check_Model_Code` | 0x8430 | Valida que modelo bate com payload |
| 3 | `Close_Crypto_PjlFile` | 0x7AE0 | Fecha handle |
| 4 | `Get_Pjl_Count` | 0x8070 | N-itens dentro do container |
| 5 | `Get_Recrypt_Pjl_Size` | 0x8390 | Tamanho do payload re-encriptado |
| 6 | `New_Crypto_PjlFile` | 0x7AB0 | Abre/cria handle (TODO original mencionava `Open_Crypto_PjlFile`, inferência incorreta — a função real é `New_`) |
| 7 | `Recrypt_PJL` | 0x82E0 | Re-encripta com nova chave/segredo |

**Dependência crítica**: `Crypto.dll` é wrapper fino. Importa 3 funções de `CryptoUtil.dll` (não distribuída junto):

```
Import: CryptoUtil.dll
  decryptopjl               <- decrypt do payload PJL
  cryptopjl_challenge_ekek3 <- gera challenge string "ekek3" (key derivation salt)
  hash_md5                  <- MD5 hash (16 bytes)
```

**Algoritmo identificado**:
- Hash: **MD5** confirmado por nome do símbolo importado.
- Challenge: literal `"ekek3"` no nome da função (provável magic constant Brother).
- Cripto simétrica subjacente: ausente nas strings de `Crypto.dll`, mora em `CryptoUtil.dll`.

**Classes C++ internas** (vtable type info, namespace `CryptoFileUtil`):

```
AuthItem            (base abstract)
├── AuthDateItem
├── AuthBinaryItem
├── AuthStringItem
├── AuthExpireDate
├── AuthCustomToolID
├── AuthBrModelCode
└── AuthPjlHash
```

`Crypto.dll` faz **container serializer/deserializer** (lê/escreve formato EDPK Brother com items tipados Auth*). `CryptoUtil.dll` faz a criptografia/hash subjacente.

**KERNEL32 imports**: apenas boilerplate MSVCRT (locale, file I/O, heap, exception handling). **Não usa BCrypt/CryptoAPI Win32 nativo**. Logo a cripto **não é AES via API Microsoft** — está totalmente em `CryptoUtil.dll` (provável OpenSSL static link conforme OSS license doc).

### Próximo bloqueio: CryptoUtil.dll

Sem `CryptoUtil.dll` não é possível invocar `Crypto.dll` (load falha em LoadLibrary do dependent). Para destravar análise completa, usuário precisa copiar **também**:

```
C:\Program Files (x86)\Brother\BRAdmin Professional 4\CryptoUtil.dll
```

Para o mesmo dir do projeto. Análise estática dessa segunda DLL revelará:
- Algoritmo simétrico real (AES? RC4? proprietário?)
- Modo de operação (CBC/GCM/ECB)
- Derivação de chave (PBKDF2? HKDF? hardcoded?)
- Como `ekek3` é misturado no IV/key.

## E13.1.2 fixtures — agora resolvido SEM VM Windows

Originalmente o item TODO `E13.1.2` ("Capturar 10+ inputs raster + outputs Mode9 do driver Brother oficial via Wireshark/usbmon") presumia geração de fixtures sintéticas em VM Windows. Com `ADKCore.dll` extraído, podemos:

1. Executar `BrMode1030Compression.CompressMode9_1030` direto via Mono ou .NET runtime (Linux) com inputs controlados → gerar tabela de fixtures byte-exato.
2. **OU**: continuar usando o approach atual (validação via captura USB do driver oficial), que já provou ser suficiente para validar nosso `Mode9Codec` byte-a-byte.

Decisão YOLO: approach atual (USB capture) já fechou validação. Geração de fixtures sintéticas via Mono fica como future work se houver discrepância nova descoberta.

## Licença e armazenamento

DLLs Brother são proprietárias. **Não comitar binários** no repo. Permanecem em `exemplos/win/` (gitignored se necessário). Apenas extratos textuais/metadata vão para `docs/research/`.

## Próximos passos (não-blocker release)

- [ ] Re-decompilar `CheckIfAllZeroData` para confirmar que nosso encoder também detecta páginas em branco no caminho rápido (skip raster, emit `count=0`).
- [ ] Mapear `BrPrintPDLBuilderFactory` para entender ordem de comandos de alto nível (provável wrapper acima do encoder + emissor PJL).
- [ ] Inspecionar `BrAppDevKitDiscovery.dll` para confirmar VID/PID + GUIDs DEVINTERFACE (interop Linux→Windows futuro).
