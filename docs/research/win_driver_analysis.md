# Análise estática do driver Windows Brother HL-L1222

> **NOTA HISTÓRICA (2026-05-12)**: pasta `exemplos/win/` removida do repo após esta análise. Refs a paths `exemplos/win/...` neste documento são históricas; o material Brother original está fora do git. Conhecimento extraído permanece neste doc + reimplementações em `src/`.

Análise de 2026-05-12, pós-release v1.1.0. Driver Windows oficial baixado pelo usuário em `exemplos/win/` (depois removida). Análise **estática apenas** (Linux, sem rodar binários Windows), via `binwalk`, `7z`, `strings`, `dnfile` (Python parser .NET).

## Policy de Reverse Engineering

> **Os binários Brother em `exemplos/win/` são exclusivamente material de RE.** São propriedade da Brother Industries (licença proprietária) e **NUNCA** devem ser:
>
> - Distribuídos junto com este projeto (gitignored em `.gitignore` linha 41).
> - Linkados, carregados ou chamados em runtime pelo nosso código.
> - Empacotados em release artifacts, deb/rpm, snap, container images.
> - Copiados para `src/`, `tests/`, `scripts/`, `cupswrapper/`, ou qualquer diretório versionado.
>
> Quando o conhecimento extraído via análise estática precisa virar código, **geramos arquivos próprios do projeto** (com licença PolyForm-NC) que reimplementam a interface ou o algoritmo, sem incluir bytes Brother. Exemplos já no projeto:
>
> | Aprendido de | Artifact próprio (PolyForm-NC) |
> |:---|:---|
> | `ADKCore.dll` → `BrMode1030Compression.CompressMode9_1030` IL | `src/infra/encoders/Mode9Codec.{hpp,cpp}` (decompilação manual em [`mode9_decompiled.md`](mode9_decompiled.md), reimplementado em C++20) |
> | `ADKCore.dll` → tipo wire Brother PCL Mode 1030 | `src/infra/encoders/BrotherBlockEncoder.{hpp,cpp}` (PJL+PCL+band layout, validado byte-a-byte vs captura USB) |
> | `BRAdmin.PF.dll` → P/Invoke targets `Crypto.dll` | Futuro `src/infra/crypto/BrCryptoPjl.{hpp,cpp}` se quisermos EDPK encrypt/decrypt — interface nossa, link contra `libcrypto` (OpenSSL system), zero binário Brother em runtime |
> | `BrMuSNMP.dll` IL | Não convertido ainda; baseline `BackchannelReader` cobre o suficiente via PJL DINQUIRE/INFO |
> | `BRAdmin.UsbNative.dll` exports `Connect/Read/Write` | `src/infra/usb/BackchannelReader.{hpp,cpp}` (já existe, libusb direto) |
> | `BrotherUpdateCheck.PCL.dll` strings URLs | Documentadas no presente arquivo, sem código cliente (E19 bloqueado de propósito) |
> | OSS license PDF (`cv_eng_license_10.pdf`) | Confirmação textual aqui, sem inclusão dos próprios PDFs |
>
> **Resumo**: tudo que aprendermos virou ou virará header/source nosso. Os arquivos Brother em `exemplos/win/` são só fonte de consulta durante o desenvolvimento, descartáveis a qualquer momento. Nada do projeto compila ou executa sem eles.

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

### CryptoUtil.dll capturada (2026-05-12 segundo turno)

Usuário forneceu instalação Brother completa em `exemplos/win/Brother/` cobrindo 18 subpastas (AppLogLib, BrBOCSwitch, BrLauncher, brmfl14h, iPrint&Scan, package, SoftwareUpdateNotification, etc). Arquivo `CryptoUtil.dll` localizado em:

```
exemplos/win/Brother/iPrint&Scan/CryptoUtil.dll
exemplos/win/Brother/iPrint&Scan/IPSMONITOR/CryptoUtil.dll
```

(2 cópias idênticas, presumivelmente para iPrint&Scan main + monitor service.)

| Campo | Valor |
|:---|:---|
| Arquitetura | PE32 i386 |
| Tamanho | 720384 bytes |
| SHA256 | `cf8683ba6bb9d4d62a966a2454218c0ad0df737a5a4869850bac9a67b6512bc9` |

**6 exports**:

| # | Nome | RVA | Função |
|:---:|:---|---:|:---|
| 1 | `cryptopjl` | 0x1510 | Encrypt PJL container |
| 2 | `cryptopjl_challenge` | 0x16C0 | Gera challenge (variant genérica) |
| 3 | `cryptopjl_challenge_ekek3` | 0x19A0 | Gera challenge com magic `"ekek3"` |
| 4 | `decryptopjl` | 0x1610 | Decrypt PJL container |
| 5 | `decryptopjl_ekek1` | 0x18F0 | Decrypt com magic `"ekek1"` |
| 6 | `hash_md5` | 0x14F0 | MD5 hash wrapper |

**Algoritmo confirmado: OpenSSL 1.0.2s (28 May 2019) static link**. Strings explícitas:

- `EVP part of OpenSSL 1.0.2s  28 May 2019`
- `AES part of OpenSSL 1.0.2s  28 May 2019`
- `SHA-256 part of OpenSSL 1.0.2s  28 May 2019`
- `MD5 part of OpenSSL 1.0.2s  28 May 2019`
- `RAND part of OpenSSL 1.0.2s  28 May 2019`
- `RSA-MD5`, `md5WithRSAEncryption` (RSA signature com MD5 hash)
- `PBE-MD5-DES`, `pbeWithMD5AndDES-CBC` (Password-Based Encryption legacy)
- DES-ECB, DES-CBC, IDEA-CBC, IDEA-ECB, RC2-CBC, RC2-ECB (todos cipher names, podem ser usados ou não)

**KERNEL32 imports**: apenas boilerplate (CreateFile/CloseHandle/etc + MSVCRT internals). **Sem BCrypt nem Win32 CryptoAPI** — toda cripto vem do OpenSSL embarcado.

### Magic constants Brother

`"ekek1"` e `"ekek3"` aparecem como sufixos em duas variants:

- `cryptopjl_challenge_ekek3` (encrypt path, re-encrypt)
- `decryptopjl_ekek1` (decrypt path inicial)

Provável protocolo:

1. Cliente recebe PJL container Brother (EDPK) lacrado com `ekek1`.
2. Cliente chama `decryptopjl_ekek1(blob)` para abrir.
3. Modifica items internos (`CryptoFileUtil::AuthBrModelCode`, `AuthPjlHash`, etc).
4. Cliente chama `cryptopjl_challenge_ekek3(...)` para re-encriptar com novo challenge (re-lacrar para outro device).
5. `hash_md5` provavelmente compõe assinatura final (`AuthPjlHash`).

Os magic strings `"ekek1"`/`"ekek3"` são provavelmente salts para derivação de chave AES — `KDF(magic || device_password || timestamp) -> AES_key` ou similar. Decompile estático de `decryptopjl_ekek1` revelaria a sequência exata.

### Próximos passos viáveis

Com Crypto.dll + CryptoUtil.dll em mãos, **análise estática completa via Ghidra** é viável e desbloqueia E19:

1. Decompile de `cryptopjl_challenge_ekek3` para extrair derivação de chave.
2. Decompile de `decryptopjl_ekek1` para identificar modo AES + IV layout.
3. Validar protocolo escrevendo decoder C++20 usando `libcrypto` (OpenSSL 1.x ou 3.x compatível) + comparar byte-a-byte contra container EDPK conhecido.
4. Implementar `crypto_pjl_open(blob, password) -> items[]` em `src/infra/crypto/` (header-only com libcrypto link).

Riscos:
- OpenSSL 1.0.2s é EOL (suporte expirou 2019). Versões modernas mudaram API; código nosso usa interface compatível ou wrapper.
- "Brick risk" para firmware OTA permanece — só testar com modelo sacrificável.
- EDPK decrypt para backup/restore é low-risk e seria primeiro target.

### Bônus: BouncyCastle no path

`exemplos/win/Brother/iPrint&Scan/BouncyCastle.Cryptography.dll` (BouncyCastle 2.5.0 — license file confirma) aparece na pasta iPrint&Scan. Não é dependência da `Crypto.dll` (que usa apenas OpenSSL embarcado em CryptoUtil), mas indica que Brother usa BouncyCastle em outras partes do iPrint&Scan (provável crypto cliente-side para .NET parts: SSL pinning, X.509 parsing, JWT, etc).

## Inventário completo de DLLs/EXEs Brother úteis (pasta `exemplos/win/Brother/`)

Instalação completa do Brother iPrint&Scan + drivers + utilitários encontrada em 21 subpastas top-level. Total ~700 MB. Arquivos úteis para o projeto:

### Configs e identificação do modelo

| Arquivo | Conteúdo útil |
|:---|:---|
| `BrLauncher/HL-L1222.ini` | URLs CDN Brother por seção: IPS, TOOL, MORE, SUPPORT, SUPPLY, SUPPLY. Código modelo CDN = `m00687`. Status Monitor command-line = `BrStMonW.exe HL-L1222 /BRINFOSHOW` |
| `brmfl14h/Brmfinfo.ini` | Driver legacy HL-1200 series com `USBPID=USB\Vid_04f9&Pid_0074` (modelo predecessor genérico, não L1222) |
| `BrLauncher/HL-1200 series.ini` | Análogo do HL-L1222 para HL-1200 series legacy |
| `iPrint&Scan/BRLMW03A.INI` | Brother Layer Manager Wrapper 03A config (Log/Wraper/Debug stubs) |
| `iPrint&Scan/IPSMONITOR/iPSMonitor.deps.json` | Dependency manifest .NET 6 do iPSMonitor (lista todas DLLs e versões) |
| `iPrint&Scan/IPSMONITOR/iPSMonitor.runtimeconfig.json` | .NET runtime config |
| `iPrint&Scan/TOOLS/OfflineChecker/BrotherOfflineChk_rc.ini` | Config offline checker (verifica conectividade USB+rede) |

### DLLs Brother CRÍTICAS (em `iPrint&Scan/`)

| DLL | Função | Relevância |
|:---|:---|:---:|
| `Crypto.dll` (373 KB native) | Wrapper EDPK (ver §Crypto.dll REAL acima) | ⭐⭐⭐ E19 |
| `CryptoUtil.dll` (720 KB native) | OpenSSL 1.0.2s static + AES/MD5/RSA (ver §CryptoUtil.dll acima) | ⭐⭐⭐ E19 |
| **`BRAdmin.UsbNative.dll`** (i386 native) | Wrapper USB nativo Win32, 6 exports: `Connect`, `Close`, `EnumerateDevices`, `Read`, `Write`, `FreeBuffers`. Pode revelar protocolo USB Brother de baixo nível | ⭐⭐⭐ |
| **`BRAdmin.UsbWrapper.dll`** (.NET) | C# wrapper sobre BRAdmin.UsbNative.dll | ⭐⭐ |
| `BRAppDevKitPrint.dll` (.NET) | Types `Brooklyn.AppDevKit.Print.*`: `ADKCorePrintService`, `ADKPrintDriver`, `ADKPrintJobSettings`, `ADKXpsDocumentWriter`, `DriverPrintJobParameters`, `PrinterIpResolver`, `CustomXPSPrintCapabilities` | ⭐⭐ |
| `BRAppDevKitDataControl.dll` (.NET) | Data control primitives | ⭐ |
| `BRAppDevKitDiscovery.dll` (.NET) | Device discovery (VID/PID/mDNS) | ⭐⭐ E15/E18 |
| `BRAppDevKitQuery2.dll` (.NET) | DINQUIRE wrappers | ⭐⭐ E14 |
| `BRAppDevKitCommon.dll` (.NET) | Common types | ⭐ |
| `BRAppDevKitCopy.WinDesktop.dll` (.NET) | Copy operations (irrelevante HL-L1222 mono-only) | — |
| `BRAppDevKitScan.dll` (.NET) | Scan (irrelevante HL-L1222 sem scanner) | — |
| `BRAppDevKitFaxTx.dll` (.NET) | Fax (irrelevante) | — |
| `ADKCore.dll` (.NET) | `BrMode1030Compression` Mode 9 encoder | ⭐⭐⭐ E13 (já analisado) |
| `ADKCore.WinDesktop.Win32.dll` (.NET) | Win32 desktop wrappers | ⭐ |
| `brlm03a.dll` (.NET) | Brother Layer Manager 03A | ⭐ |
| `brlm04a.dll` (.NET) | Brother Layer Manager 04A | ⭐ |
| `BRLMW03A.DLL` (native) | LM Wrapper 03A native | ⭐ |
| `brml04DllWrapper.dll` / `brml04Wrapper.dll` (.NET) | LM 04A wrappers | ⭐ |
| `BrMuSNMP.dll` (.NET) | SNMP MIB stack (já tem excerpt Ghidra) | ⭐⭐ |
| `BrotherUpdateCheck.dll` / `BrotherUpdateCheck.PCL.dll` (.NET) | Update service URLs (já analisado) | ⭐⭐ |
| `BRAdmin.Common.dll` / `BRAdmin.PF.dll` (.NET) | BRAdmin Pro 4 logic (referenciam Crypto.dll P/Invoke) | ⭐⭐⭐ |

### EXEs standalone úteis (debugging/inspection)

| EXE | Função | Relevância |
|:---|:---|:---:|
| `iPrint&Scan/TOOLS/OfflineChecker/BrotherOfflineChk.exe` | Offline checker GUI | ⭐⭐ |
| `iPrint&Scan/TOOLS/OfflineChecker/BrotherUSBTool.exe` | **USB tool standalone** — rodar em VM Windows + capturar com `usbmon` pode revelar comandos USB nunca vistos | ⭐⭐⭐ |
| `iPrint&Scan/TOOLS/OfflineChecker/BrotherNetTool.exe` | Network tool | ⭐⭐ |
| `iPrint&Scan/UsbAppControl/USBAppControl.exe` | USB app control | ⭐⭐ |
| `iPrint&Scan/Updater/iPSUpdater.exe` | Auto-updater iPrint&Scan | ⭐ |
| `DriverInfoTool/DriverInfoTool.exe` | Driver info introspection | ⭐⭐ |
| `SoftwareUpdateNotification/*.exe` | Service de notificação updates (4 exes) | ⭐ |
| `HttpToUsbBridge/HttpToUsbBridge.exe` | **HTTP→USB bridge** — útil para expor impressora USB via HTTP/REST | ⭐⭐⭐ |
| `Uninst/BrUninstTool.exe` | Uninstaller (irrelevante) | — |
| `BrBOCSwitch/BrBOCSwitch.exe` | BOC Switch (irrelevante L1222) | — |

### Recursos adicionais

- `iPrint&Scan/Converter/lib/CSDK/ssdoc-schema3.xsd` — XML Schema Document Brother (provável formato de configuração interna).
- `iPrint&Scan/Resources/License/` — 8+ licenses de OSS embarcada (BouncyCastle, System.Security.Cryptography.*, etc).
- `iPrint&Scan/Updater/<locale>/iPSUpdater.resources.dll` — localizações em 25+ idiomas.
- `SoftwareUpdateNotification/` — 23 MB de subpasta com DLLs reutilizadas + service binaries.

### Achados de alto valor para próximas sprints

1. **`BRAdmin.UsbNative.dll`** decompilação revelaria USB protocol Brother completo (`Connect`, `EnumerateDevices`, `Read`, `Write` interface). Permite confirmar se nosso `BackchannelReader` é byte-equivalente.
2. **`BRAppDevKitDiscovery.dll`** mapeia VID/PID + mDNS discovery — útil para E15 (Discovery USB tipada).
3. **`BRAppDevKitQuery2.dll`** lista DINQUIRE commands aceitos pelo firmware — útil para E14 (telemetria firmware completa).
4. **`BrotherUSBTool.exe`** standalone rodável em VM Windows + `usbmon` Linux pode revelar comandos USB ainda não documentados pelo projeto.
5. **`HttpToUsbBridge.exe`** dá ideia de feature alternativa para o projeto: expor `brhll1222d` como serviço HTTP/REST (E9.x?).
6. **`BrotherUpdateCheck.dll`** já analisada (URLs CDN Brother extraídas) — explica fluxo update.
7. Schema `ssdoc-schema3.xsd` documenta formato de configuração XML que pode ser convertido para JSON estruturado equivalente ao nosso `JobConfig`.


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
