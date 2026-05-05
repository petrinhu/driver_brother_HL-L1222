#!/bin/bash
# Script de automação de registro
TOKEN=$(curl -s -H "Authorization: token $FORGEJO_TOKEN" -X POST https://codeberg.org/api/v1/repos/petrinhu/driver_brother_HL-L1222/actions/runners/registration-token | grep -o '"token":"[^"]*"' | cut -d'"' -f4)

if [ ! -z "$TOKEN" ]; then
    sudo /usr/local/bin/forgejo-runner register --no-interactive --instance https://codeberg.org --token $TOKEN --name $(hostname)-runner --labels docker
    sudo systemctl restart forgejo-runner
    echo "Registro concluído."
else
    echo "Falha ao obter token."
fi
