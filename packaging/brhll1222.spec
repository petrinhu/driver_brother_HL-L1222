%global debug_package %{nil}

Name:           brhll1222
Version:        1.3.0
Release:        1%{?dist}
Summary:        Driver nativo Brother HL-L1222 (C++20, CUPS, libusb, Qt6)

License:        PolyForm-Noncommercial-1.0.0
URL:            https://codeberg.org/petrinhu/driver_brother_HL-L1222
Source0:        %{name}-%{version}.tar.gz

BuildRequires:  gcc-c++ >= 13
BuildRequires:  cmake >= 3.16
BuildRequires:  ninja-build
BuildRequires:  qt6-qtbase-devel
BuildRequires:  qt6-qtdeclarative-devel
BuildRequires:  cups-devel
BuildRequires:  cups-filters
BuildRequires:  openssl-devel
BuildRequires:  gtest-devel
BuildRequires:  gmock-devel
BuildRequires:  systemd-rpm-macros

Requires:       cups
Requires:       cups-filters
Requires:       qt6-qtbase
Requires:       openssl-libs
Requires(post): systemd
Requires(preun): systemd
Requires(postun): systemd

%description
Driver Linux nativo, license PolyForm-Noncommercial-1.0.0, para a
impressora Brother HL-L1222. Implementa pipeline CUPS via libusb
(rastertobrother filter + PPD), telemetria USB Bulk IN, GUI Qt6,
HTTP-USB bridge REST opcional, e codec CRYPTOPJL parcial. Reverse
engineered byte-a-byte do driver Windows oficial Brother com
validacao em hardware real (folha fisica Lorem Ipsum 600 dpi A4).

Componentes:
  brhll1222d        daemon background (modo CUPS filter).
  rastertobrother   CUPS filter PWG raster -> PJL+PCL Mode 1030.
  brhll1222.ppd     PPD CUPS proprio.
  brhll1222-admin   CLI admin (status/identity/maintenance/etc).
  brhll1222-bridge  HTTP REST gateway (opt-in, systemd unit).
  brhll1222-edpk    CLI inspect/verify EDPK containers.
  brhll1222gui      GUI Qt6 (fila, diagnostico, configuracao).

Reconhece HL-L1222 via VID/PID 04f9:0738 (sysfs); acessa via libusb
exclusivamente (modulo kernel usblp em blacklist).

%prep
%autosetup -n %{name}-%{version}

%build
%cmake -GNinja -DCMAKE_BUILD_TYPE=Release
%cmake_build

%install
# Fedora %cmake usa redhat-linux-build/ como build dir
BUILD_DIR=$(ls -d *build 2>/dev/null | head -1)
if [[ -z "$BUILD_DIR" ]]; then
    BUILD_DIR=build
fi
echo "Using BUILD_DIR=$BUILD_DIR"
# Binarios principais em /usr/bin (não /usr/local pra padrão RPM)
install -Dm0755 ${BUILD_DIR}/driver_daemon       %{buildroot}%{_bindir}/brhll1222d
install -Dm0755 ${BUILD_DIR}/brhll1222-admin     %{buildroot}%{_bindir}/brhll1222-admin
install -Dm0755 ${BUILD_DIR}/brhll1222-bridge    %{buildroot}%{_bindir}/brhll1222-bridge
install -Dm0755 ${BUILD_DIR}/brhll1222-edpk      %{buildroot}%{_bindir}/brhll1222-edpk
install -Dm0755 ${BUILD_DIR}/brhll1222gui        %{buildroot}%{_bindir}/brhll1222gui
install -Dm0755 ${BUILD_DIR}/rastertobrother     %{buildroot}%{_libdir}/cups/filter/rastertobrother
install -Dm0755 ${BUILD_DIR}/usb-decode          %{buildroot}%{_bindir}/usb-decode

# PPD
install -Dm0644 cupswrapper/brhll1222.ppd \
    %{buildroot}%{_datadir}/cups/model/brhll1222.ppd

# systemd units
install -Dm0644 scripts/brhll1222d.service \
    %{buildroot}%{_unitdir}/brhll1222d.service
install -Dm0644 scripts/brhll1222-bridge.service \
    %{buildroot}%{_unitdir}/brhll1222-bridge.service

# udev + modprobe
install -Dm0644 scripts/udev/99-brother-l1222.rules \
    %{buildroot}%{_udevrulesdir}/99-brother-l1222.rules
install -Dm0644 scripts/modprobe.d/blacklist-usblp.conf \
    %{buildroot}%{_sysconfdir}/modprobe.d/blacklist-usblp.conf

%post
# Reload udev rules + descarregar usblp se carregado
%udev_rules_update
modprobe -r usblp 2>/dev/null || :
%systemd_post brhll1222d.service
%systemd_post brhll1222-bridge.service
echo ""
echo "Brother HL-L1222 driver instalado."
echo "Pipeline CUPS via libusb (modulo usblp em blacklist)."
echo ""
echo "Adicione seu usuario ao group lp para acessar /dev/usb/lpN se"
echo "carregar usblp manualmente para dev tools:"
echo "  sudo usermod -aG lp \$USER  (logout/login para efetivar)"
echo ""
echo "Para criar fila CUPS (printer plugada):"
echo "  sudo lpadmin -p brhll1222 -E -v \"\$(lpinfo -v | awk '/Brother\\\/HL-L1222/{print \$2; exit}')\" -P %{_datadir}/cups/model/brhll1222.ppd"
echo ""
echo "Para habilitar HTTP-USB bridge (opt-in, default disabled):"
echo "  sudo systemctl enable --now brhll1222-bridge.service"

%preun
%systemd_preun brhll1222d.service
%systemd_preun brhll1222-bridge.service

%postun
%systemd_postun_with_restart brhll1222d.service
%systemd_postun_with_restart brhll1222-bridge.service
%udev_rules_update

%files
%license LICENSE
%doc README.md CHANGELOG.md TODO.md CONTRACT.md
%{_bindir}/brhll1222d
%{_bindir}/brhll1222-admin
%{_bindir}/brhll1222-bridge
%{_bindir}/brhll1222-edpk
%{_bindir}/brhll1222gui
%{_bindir}/usb-decode
%{_libdir}/cups/filter/rastertobrother
%{_datadir}/cups/model/brhll1222.ppd
%{_unitdir}/brhll1222d.service
%{_unitdir}/brhll1222-bridge.service
%{_udevrulesdir}/99-brother-l1222.rules
%config(noreplace) %{_sysconfdir}/modprobe.d/blacklist-usblp.conf

%changelog
* Mon Jun 02 2026 Petrus Silva Costa <petrinhu@yahoo.com.br> - 1.3.0-1
- Release v1.3.0: downscale adaptativo 600->300dpi para paginas
  densas (MEMORY FULL em firmware 1 MB RAM). PageDownscaler estima
  footprint por encode-to-memory; se > ~900 KB, decima 2x2 OR antes
  de encodar. CRM.pdf: 503 KB (era 1,23 MB), imprime sem MEMORY FULL.
  MemoryFullDetector via cupsBackChannelRead() para erro honesto
  (exit!=0 + ERROR: no stderr em vez de silent-discard).
  LibusbBackchannel via dlopen (zero dep nova de build/RPM).
  Fix BrotherBlockEncoder: PCL &u..D/*t..R hardcoded 600 -> condicional
  a resolution. 174 testes verdes (era 142). Validado em hardware.

* Wed May 13 2026 Petrus Silva Costa <petrinhu@yahoo.com.br> - 1.2.1-1
- Patch release: housekeeping repo + CI infra. Remove exemplos/
  (~1.6 GB material RE Brother) e runner/ (Forgejo Runner vendored)
  do tracking. CI Codeberg: runs-on docker (runner local) em vez
  de codeberg-small (cancelamentos por quota shared pool).
- Refatoracao CLAUDE.md hub-and-spoke (3 niveis: global/vault/projeto).
- Sem mudancas funcionais no driver. 142 tests passing.

* Tue May 12 2026 Petrus Silva Costa <petrinhu@yahoo.com.br> - 1.2.0-1
- Release v1.2.0: HTTP-USB Bridge, EDPK skeleton, query catalog
  expansion, RE outputs Ghidra (CryptoUtil/Crypto/BRAdmin.UsbNative/
  BrMuSNMP/brlm04a), GUI Diagnostico expandido, PPD MediaWeight.
- 24 commits desde v1.1.0. 142 tests passing. Validado em hardware.

* Sat May 09 2026 Petrus Silva Costa <petrinhu@yahoo.com.br> - 1.1.0-1
- Release v1.1.0 stable: CUPS integration nativa, Brother PCL Mode 1030
  encoder, telemetria firmware via Bulk IN, libusb-only architecture,
  Qt6 GUI expandida.

* Sat May 02 2026 Petrus Silva Costa <petrinhu@yahoo.com.br> - 1.0.0-1
- Release inicial v1.0.0: arquitetura 4-camadas (gui/daemon/domain/
  infra), encoder RLE+PJL, daemon Unix socket + telemetria, GUI Qt6
  MVVM, suite de testes T1-T14, auditoria A1-A10.
