#ifndef BRCM_PACKAGE_HPP
#define BRCM_PACKAGE_HPP

#include <cstdint>
#include <string>
#include <vector>

// BRCUSTOMMODE / BRCM0001 — sub-protocolo Brother de blobs binários sobre
// PJL. Decifrado de `BRAdmin.PF.dll` (Umbrella.PF.Control.Deploy.
// SettingNativeConvertHelper.PJLWrapper). Permite read/write de
// configurações avançadas, deploy, secure print.
//
// Wire format (E12):
//   \x1B%-12345X@PJL\r\n
//   @PJL ENTER LANGUAGE=BRCUSTOMMODE\r\n
//   BRCM0001\r\n
//   begin_header{command=R|W,reboot=N,size=N,archive=B,encrypt=B}end_header\r\n
//   begin_data{<bytes>}end_data
//   \x1B%-12345X
//
// Resposta tem mesmo layout com `command=A` (ack) e `errorcode=N`.

enum class BrcmCommand : char {
    Read = 'R',
    Write = 'W',
    Ack = 'A',
};

// Vide PJLWrapper.ErrorType (DLL Brother). 13 códigos.
enum class BrcmErrorCode : std::uint8_t {
    None = 0,
    UnsupportedCommand = 1,
    InvalidHeader = 2,
    InvalidData = 3,
    SizeMismatch = 4,
    Unauthorized = 5,
    NotFound = 6,
    DeviceBusy = 7,
    InternalError = 8,
    PermissionDenied = 9,
    EncryptionMismatch = 10,
    ArchiveError = 11,
    AttributeError = 12,
};

struct BrcmHeader {
    BrcmCommand command = BrcmCommand::Read;
    bool reboot = false;
    std::uint32_t size = 0;
    bool archive = false;
    bool encrypt = false;
    BrcmErrorCode error_code = BrcmErrorCode::None;  // populado em respostas
};

struct BrcmPackage {
    BrcmHeader header;
    std::vector<std::uint8_t> data;
};

class BrcmPackageEncoder {
public:
    // Serializa BrcmPackage no formato wire BRCM0001.
    [[nodiscard]] static std::vector<std::uint8_t>
    encode(const BrcmPackage& pkg);
};

class BrcmPackageDecoder {
public:
    // Parseia resposta BRCM0001. Lança std::runtime_error se malformada.
    [[nodiscard]] static BrcmPackage
    decode(const std::vector<std::uint8_t>& bytes);
};

#endif  // BRCM_PACKAGE_HPP
