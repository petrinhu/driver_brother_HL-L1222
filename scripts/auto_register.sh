#!/bin/bash
TOKEN=$(curl -s -H "Authorization: token $FORGEJO_TOKEN" -X POST https://codeberg.org/api/v1/repos/petrinhu/driver_brother_HL-L1222/actions/runners/registration-token | grep -o '"token":"[^"]*"' | cut -d'"' -f4)
if [ -z "$TOKEN" ]; then
    echo "Falha ao obter token"
    exit 1
fi
sudo /usr/local/bin/forgejo-runner register --no-interactive --instance https://codeberg.org --token "$TOKEN" --name "runner-fedora-$(hostname)" --labels docker
sudo systemctl restart forgejo-runner
