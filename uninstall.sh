#!/usr/bin/env bash
# Desinstala lo que puso installer.sh: los binarios de ~/.local/bin, los datos de
# ~/.local/share/stardew-valley-g14 (salvo las partidas guardadas, en saves/), las configs de
# ~/.config/stardew-valley-g14, las entradas del menú de aplicaciones, los accesos del Escritorio y
# el log de la instalación. Las dependencias del sistema quedan instaladas.
#
# Se corre suelto, sin el código:
#   curl -fsSL https://raw.githubusercontent.com/jerod1903/tp-taller-2026c2-grupo-14/develop/uninstall.sh | bash

set -euo pipefail

NAME="stardew-valley-g14"
DATA="$HOME/.local/share/$NAME"
APPS="$HOME/.local/share/applications"
PROGRAMS=(server client editor)

for id in "${PROGRAMS[@]}"; do
    rm -f "$HOME/.local/bin/$NAME-$id" "$APPS/$NAME-$id.desktop"
done
update-desktop-database "$APPS" 2>/dev/null || true
rm -rf "$DATA/Assets" "$DATA/maps" "$DATA/launchers"
rm -rf "$HOME/.config/$NAME"
rm -rf "${XDG_CACHE_HOME:-$HOME/.cache}/$NAME"
# Si no quedaron partidas guardadas, la carpeta vacía tampoco
rmdir "$DATA" 2>/dev/null || true

desktop="$(xdg-user-dir DESKTOP 2>/dev/null || true)"
if [ -z "$desktop" ] || [ "$desktop" = "$HOME" ]; then
    desktop="$HOME/Desktop"
fi
for id in "${PROGRAMS[@]}"; do
    rm -f "$desktop/$NAME-$id.desktop"
done
# Los server.sh, client.sh y editor.sh de versiones anteriores del instalador
for launcher in server.sh client.sh editor.sh; do
    if grep -qs "Lo generó installer.sh" "$desktop/$launcher"; then
        rm -f "$desktop/$launcher"
    fi
done

echo "Desinstalado."
if [ -d "$DATA/saves" ]; then
    echo "Las partidas guardadas siguen en $DATA/saves"
fi
