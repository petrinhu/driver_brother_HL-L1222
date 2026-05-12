# Install & Run

## Instalação

`scripts/install.sh` faz:

1. Instala build deps via `dnf5`.
2. `cmake --build` Release com Ninja.
3. Deploy binários para `/usr/local/bin/`:
   - `brhll1222d` (daemon)
   - `brhll1222-admin` (CLI BRCM + telemetria)
   - `brhll1222-bridge` (HTTP-USB bridge, opt-in)
   - `brhll1222-edpk` (CLI EDPK inspect/verify)
4. `rastertobrother` filter em `/usr/lib/cups/filter/`.
5. PPD em `/usr/share/cups/model/brhll1222.ppd`.
6. systemd unit `brhll1222d.service` em `/etc/systemd/system/` (NÃO habilitada por default; daemon é spawned como CUPS filter).
7. systemd unit `brhll1222-bridge.service` (opt-in).
8. udev rule `99-brother-l1222.rules` em `/etc/udev/rules.d/`.
9. modprobe blacklist `usblp` em `/etc/modprobe.d/`.
10. `usermod -aG lp $USER` (precisa relogin para efetivar).
11. Cria fila CUPS `brhll1222` via `lpadmin` se hardware detectado.

Requer sudo.

## RPM Fedora (v1.2.0+)

```bash
sudo dnf install \
  https://codeberg.org/petrinhu/driver_brother_HL-L1222/releases/download/v1.2.0/brhll1222-1.2.0-1.fc43.x86_64.rpm
```

`packaging/brhll1222.spec` no repo é a fonte canônica. Build local:

```bash
rpmdev-setuptree
tar czf ~/rpmbuild/SOURCES/brhll1222-1.2.0.tar.gz brhll1222-1.2.0/
rpmbuild -bb packaging/brhll1222.spec
```

## Run

### Pipeline CUPS (padrão usuário)

```bash
lp -d brhll1222 documento.pdf
lp -d brhll1222 -o media=A4 -o Resolution=600dpi doc.pdf
BR_PAGES_PER_JOB=10 lp -d brhll1222 livro.pdf
```

### HTTP-USB Bridge (opt-in)

```bash
sudo systemctl enable --now brhll1222-bridge.service
curl http://127.0.0.1:9100/health
curl -X POST --data-binary @doc.pdf http://127.0.0.1:9100/print
```

### CLI admin

```bash
brhll1222-admin status
brhll1222-admin identity
brhll1222-admin all              # todos queries
brhll1222-admin --persist setsleep 30
```

### CLI EDPK

```bash
brhll1222-edpk inspect file.edpk
brhll1222-edpk verify file.edpk
```

## IPC e logs

- Unix socket telemetry: `/tmp/brhll1222.sock` (daemon ↔ GUI).
- Audit logs estruturados: `saude.json` e `errors.json` no working dir do daemon.
- `journalctl -u brhll1222-bridge.service` (bridge logs systemd).
- `journalctl -u cups` (pipeline CUPS).
