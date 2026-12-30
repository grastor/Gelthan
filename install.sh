#!/usr/bin/env bash
set -euo pipefail
# Run inside WSL. This installs only this plugin and its own path config.
base="$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")" && pwd)"
config_home="${XDG_CONFIG_HOME:-$HOME/.config}"
plugin_dir="${OPENCODE_CONFIG_DIR:-$config_home/opencode}/plugins"
private_dir="$config_home/gelthan"
plugin="$plugin_dir/gelthan.js"
if [[ "${1:-}" == --uninstall ]]; then
  if [[ -f "$private_dir/exe-path" ]]; then
    IFS= read -r exe < "$private_dir/exe-path" || true
    if [[ -n "${exe:-}" && -f "$exe" ]]; then "$exe" --stop || true; fi
  fi
  if [[ -f "$plugin" ]] && grep -q '^// Gelthan — managed by install.sh.' "$plugin"; then rm -- "$plugin"; fi
  rm -f -- "$private_dir/exe-path"
  rmdir -- "$private_dir" 2>/dev/null || true
  echo 'Gelthan desinstalado de WSL. Puedes borrar la carpeta de Windows.'; exit 0
fi
if ! command -v opencode >/dev/null 2>&1; then echo 'No encuentro opencode en el PATH de WSL.' >&2; exit 1; fi
if ! command -v wslpath >/dev/null 2>&1; then echo 'Ejecuta este script desde WSL.' >&2; exit 1; fi
exe="${1:-$base/Gelthan.exe}"
if [[ ! -f "$exe" ]]; then echo "No encuentro Gelthan.exe: $exe" >&2; exit 1; fi
exe="$(realpath -- "$exe")"
# Do not install a Linux-only path; Windows process must be able to access its own .exe.
winpath="$(wslpath -w "$exe")"
if [[ ! "$winpath" =~ ^[A-Za-z]: ]]; then
  echo 'Extrae el ZIP en una carpeta de Windows (por ejemplo Descargas) y ejecuta el script desde /mnt/c/...' >&2; exit 1
fi
version="$(opencode --version 2>/dev/null || true)"
major="${2:-}"
if [[ -z "$major" ]]; then
  if [[ "$version" =~ (^|[^0-9])([12])\.[0-9]+\.[0-9]+ ]]; then major="${BASH_REMATCH[2]}"; else
    echo "No pude detectar OpenCode 1.x/2.x: $version. Ejecuta bash install.sh \"$exe\" 1 (o 2) según tu versión." >&2; exit 1
  fi
fi
if [[ "$major" != 1 && "$major" != 2 ]]; then echo 'Indica 1 o 2 como segundo parámetro.' >&2; exit 1; fi
if [[ -f "$plugin" ]] && ! grep -q '^// Gelthan — managed by install.sh.' "$plugin"; then echo "Ya existe un plugin ajeno en $plugin: no lo sobrescribo." >&2; exit 1; fi
# Stop the old managed Gelthan resident process before updating its path/protocol.
# The user has been asked to close OpenCode before installation.
if [[ -f "$plugin" && -f "$private_dir/exe-path" ]]; then
  IFS= read -r previous_exe < "$private_dir/exe-path" || true
  if [[ -n "${previous_exe:-}" && -f "$previous_exe" ]]; then
    if ! "$previous_exe" --stop; then
      echo 'No pude cerrar la instancia anterior. Cierra Gelthan con clic derecho y repite la instalación.' >&2
      exit 1
    fi
  fi
fi
# Migrate only the plugin installed by the previous OpenCode Buddy installer.
legacy_plugin="$plugin_dir/opencode-buddy.js"
legacy_config="$config_home/opencode-buddy/exe-path"
if [[ -f "$legacy_plugin" ]] && grep -q '^// OpenCode Buddy — managed by install.sh.' "$legacy_plugin"; then
  if [[ -f "$legacy_config" ]]; then
    IFS= read -r old_exe < "$legacy_config" || true
    if [[ -n "${old_exe:-}" && -f "$old_exe" ]]; then "$old_exe" --stop || true; fi
  fi
  rm -- "$legacy_plugin"
  echo 'Plugin anterior de OpenCode Buddy sustituido por Gelthan.'
fi
mkdir -p -- "$private_dir" "$plugin_dir"
# Prepare both files locally, then atomically replace just our own files.
tmp1="$(mktemp "$private_dir/.path.XXXXXX")"; tmp2="$(mktemp "$plugin_dir/.buddy.XXXXXX")"
trap 'rm -f -- "$tmp1" "$tmp2"' EXIT
printf '%s\n' "$exe" > "$tmp1"
cat "$base/plugin/common.mjs" "$base/plugin/v$major.mjs" > "$tmp2"
chmod 600 "$tmp1" "$tmp2"; mv -f -- "$tmp1" "$private_dir/exe-path"; mv -f -- "$tmp2" "$plugin"
printf 'Gelthan instalado para OpenCode %s (API V%s).\n' "$version" "$major"
printf 'Plugin: %s\nEXE: %s\n' "$plugin" "$winpath"
echo 'Reinicia OpenCode por completo. Para probar ahora: ejecuta Gelthan.exe con doble clic (reposo), --preview-bored (aburrimiento) o --demo (chat de ejemplo).'
