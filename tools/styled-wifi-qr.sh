#!/bin/bash
# Styled Wi-Fi QR code generator (round dots, ring finder patterns, Wi-Fi logo, network name in clear), error correction level H. Needs qrencode, ImageMagick (and zbarimg for the check).
# Usage: styled-wifi-qr.sh "<WIFI: payload>" out.png
set -u
PAYLOAD="${1}"; OUT="${2}"; S=24; M=8    # S = pixels per module, M = white margin (modules), as in the sample
MAT=$(qrencode -l H -m 0 -t ASCII "${PAYLOAD}" | sed 's/##/1/g; s/  /0/g')
N=$(printf '%s\n' "${MAT}" | head -1 | tr -d '\n' | wc -c); W=$(( (N + 2 * M) * S ))
C=$(( W / 2 )); LR=$(( N * S * 25 / 100 / 2 ))   # logo radius: disc diameter = 25 % of the code width
DRAW=$(printf '%s\n' "${MAT}" | awk -v n="${N}" -v s="${S}" -v m="${M}" -v c="${C}" -v lr="${LR}" '
  { for (x = 1; x <= length($0); x++) if (substr($0, x, 1) == "1") {
      i = x - 1; j = NR - 1
      if ((i < 7 && j < 7) || (i >= n - 7 && j < 7) || (i < 7 && j >= n - 7)) continue   # finder patterns
      cx = (i + m) * s + s / 2; cy = (j + m) * s + s / 2
      if ((cx - c) ^ 2 + (cy - c) ^ 2 < (lr + s) ^ 2) continue                          # logo area
      printf "circle %d,%d %d,%d ", cx, cy, cx + s * 0.36, cy } }')
FIND=""
for o in "0 0" "$(( N - 7 )) 0" "0 $(( N - 7 ))"; do
  set -- ${o}; fx=$(( ($1 + M) * S + 7 * S / 2 )); fy=$(( ($2 + M) * S + 7 * S / 2 ))
  FIND+="stroke #555555 stroke-width ${S} fill none circle ${fx},${fy} $(( fx + 3 * S )),${fy} "
  FIND+="stroke none fill #555555 circle ${fx},${fy} $(( fx + 13 * S / 10 )),${fy} "
done
# Wi-Fi logo: blue disc with a white ring, 3 white arcs and a dot.
a1=$(( LR * 66 / 100 )); a2=$(( LR * 38 / 100 )); dy=$(( LR * 24 / 100 )); lw=$(( LR * 17 / 100 ))
LOGO="stroke none fill white circle ${C},${C} $(( C + LR + S / 2 )),${C} fill #5590F0 circle ${C},${C} $(( C + LR )),${C} "
LOGO+="fill none stroke white stroke-width ${lw} stroke-linecap round "
for r in "${a1}" "${a2}"; do LOGO+="arc $(( C - r )),$(( C + dy - r )) $(( C + r )),$(( C + dy + r )) 222,318 "; done
LOGO+="stroke none fill white circle ${C},$(( C + dy )) $(( C + lw * 4 / 5 )),$(( C + dy )) "
SSID=$(printf "%s" "${PAYLOAD}" | sed -E "s/.*[:;]S:(([^;\\]|\\\\.)*).*/\\1/; s/\\\\(.)/\\1/g")
convert -size "${W}x${W}" xc:white -fill black -draw "${DRAW}" -draw "${FIND}" -draw "${LOGO}" \
  -gravity north -fill "#333333" -font DejaVu-Sans -pointsize $(( S * 17 / 10 )) -annotate +0+$(( (M + N) * S + S * 2 )) "${SSID}" "${OUT}"
echo "${OUT}: ${W}x${W}, ${N}x${N} modules, decoded: $(zbarimg -q "${OUT}" 2>/dev/null || echo 'NOT READABLE')"
