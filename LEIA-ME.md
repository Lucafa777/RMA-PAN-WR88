# RMA PAN-WR88

Channel strip grátis: VST3 (Windows, Mac e Linux), AU (Mac) e LV2 (Linux).

## Instalar no Windows a partir do código

1. Instale o compilador e o CMake, se ainda não tiver. No PowerShell normal, um comando de cada vez:

   ```powershell
   winget install --id Microsoft.VisualStudio.2022.BuildTools --override "--wait --passive --add Microsoft.VisualStudio.Workload.VCTools --includeRecommended"
   ```

   ```powershell
   winget install --id Kitware.CMake
   ```

2. Feche o Reaper e dê dois cliques em `atualizar.bat`. Ele compila, testa e instala.
3. No Reaper: **Options > Preferences > Plug-ins > VST > Re-scan**. Procure por `RMA PAN-WR88`.

## Usar

| Controle | O que faz |
|---|---|
| Volume | Nível final, depois do EQ |
| Pan | Esquerda e direita |
| Gain | Nível que entra no pré. Quanto mais alto, mais satura |
| Peak | Acende quando faltam 6 dB para o pré clipar |
| Line / Pad / Mic | Quanto o pré trabalha: limpo, mais quente ou saturado. Um de cada vez, para qualquer instrumento |
| Bias | Cold: fino, granulado, falhando quando a nota morre. Hot: encorpado e redondo, com harmônicos pares. No centro, o som da mesa |
| Equalizer | High em 4, 8 ou 12 kHz; Mid de 400 Hz a 6,3 kHz; Low em 60, 120 ou 240 Hz; ±12 dB |
| 80 Hz | Corte de graves, 18 dB por oitava |
| Phase | Inverte a polaridade |
| Oversampling | Off, 2x, 4x ou 8x. Quanto maior, mais limpa a distorção e maior o uso de CPU. Off não tem latência |

- **Dois cliques** em um controle voltam ao padrão. **Botão direito** abre o campo para digitar o valor.
- O visor mostra o valor do controle que está sob o mouse. Clique no visor para abrir os presets.
- Os presets de fábrica não mexem em Volume, Pan, Phase nem Oversampling. Os seus ficam em `%APPDATA%\RMA\PAN-WR88\Presets`.
