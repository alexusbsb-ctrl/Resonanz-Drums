# Resonanz-Drums

Instrumento **VST3 de bateria para Windows x64**, desenvolvido em C++17 com JUCE 8.0.6. Este pacote contém **o código-fonte**, não um VST3 já compilado. O GitHub Actions compila, testa e entrega o plugin instalável, sem exigir Visual Studio no seu computador.

## O que está incluído

- Onze instrumentos: bumbo, caixa, tom grave, tom agudo, chimbal fechado, chimbal aberto, crash, ride, crash 2 (com subida, baseado no Shady Crash), clap e shaker.
- Physical Modeling Synthesis por modelos modais de membranas e placas metálicas, com amortecimento dependente do modo e ruído procedural filtrado para esteira e ataque.
- Nenhum sample, SoundFont ou arquivo de áudio é necessário.
- 32 vozes, resposta à velocidade MIDI, saída estéreo e abafamento do chimbal aberto pelo fechado.
- Oito pads clicáveis e volumes individuais; afinação, duração, dureza do ataque e volume geral.
- Automação dos 16 parâmetros e restauração dos controles ao salvar/reabrir o projeto na DAW.
- Eventos MIDI renderizados na posição da amostra dentro de cada bloco.
- Saturação suave de segurança na saída e suavização de 20 ms no ganho geral.

## 1. Enviar o projeto ao GitHub

1. Extraia o ZIP em uma pasta no seu computador Windows.
2. Crie um repositório no GitHub. Um repositório público é a opção mais simples para distribuir esta versão aberta, observando a licença abaixo.
3. No repositório, clique em **Add file → Upload files**.
4. Envie **o conteúdo da pasta extraída**, com `CMakeLists.txt`, `Source`, `tests` e **a pasta oculta `.github`** na raiz do repositório. Não envie apenas o ZIP nem crie uma pasta adicional contendo o projeto.
5. Confirme em **Commit changes**. O arquivo precisa aparecer como `.github/workflows/build-windows.yml` no repositório.
6. Se o upload pela página não incluir a pasta oculta, crie `.github/workflows/build-windows.yml` pelo botão **Add file → Create new file** e cole o conteúdo do arquivo fornecido no ZIP. Alternativamente, use GitHub Desktop para enviar a pasta completa.

Estrutura correta:

```text
seu-repositorio/
├── .github/workflows/build-windows.yml
├── CMakeLists.txt
├── LICENSE
├── README.md
├── THIRD_PARTY_NOTICES.md
├── JUCE_LICENSE.md
├── AGENTS.md
├── Source/
│   ├── DrumEngine.h
│   ├── DrumEngine.cpp
│   ├── PluginProcessor.h
│   ├── PluginProcessor.cpp
│   ├── PluginEditor.h
│   └── PluginEditor.cpp
└── tests/DrumEngineTests.cpp
```

## 2. Compilar e baixar

1. Abra a aba **Actions** e habilite as ações do repositório, se solicitado.
2. Abra **Build Resonanz-Drums Windows VST3**. A compilação começa automaticamente a cada envio; também é possível clicar em **Run workflow**.
3. Aguarde a execução terminar com sucesso. O processo baixa o JUCE fixado em uma revisão específica, usa Windows Server 2022/Visual Studio 2022 e compila somente VST3 x64.
4. Na página da execução, baixe **Artifacts → Resonanz-Drums-Windows-x64**. É necessário estar conectado ao GitHub para baixar o artefato.
5. Extraia o download do GitHub e, em seguida, o arquivo `Resonanz-Drums-Windows-x64.zip` que está dentro dele.

Os artefatos ficam disponíveis por 30 dias. Basta executar novamente a ação para obter outro download. Não há publicação automática de release, assinatura digital nem instalador MSI. As condições e eventuais cotas do GitHub Actions dependem da sua conta.

## 3. Instalar no Windows

Copie **a pasta inteira** `Resonanz-Drums.vst3` para:

```text
C:\Program Files\Common Files\VST3\Resonanz-Drums.vst3
```

A cópia em `Program Files` pode exigir autorização de administrador. Não copie apenas o arquivo binário interno: preserve a estrutura `Contents/x86_64-win` e os recursos/metadados gerados pelo JUCE.

Abra sua DAW Windows de 64 bits com suporte a instrumentos VST3, atualize a lista de plugins e insira **Resonanz-Drums** em uma pista de instrumento. Envie notas MIDI ou use os pads para testar. Os pads precisam que a DAW esteja processando áudio e não gravam notas MIDI na pista.

Se o Windows indicar uma biblioteca de runtime ausente, instale o **Microsoft Visual C++ Redistributable 2015–2022 x64** pelo site oficial da Microsoft. Este projeto não inclui binários de terceiros nem certificado de assinatura.

## Mapa MIDI

Aceita notas em qualquer canal MIDI. Canal 10 é a convenção General MIDI, mas não é obrigatório.

| Instrumento | Notas MIDI aceitas | Nota do pad |
|---|---|---|
| Bumbo | 35, 36 | 36 |
| Caixa | 38, 40 | 38 |
| Tom grave | 41, 43, 45 | 43 |
| Tom agudo | 47, 48, 50 | 48 |
| Chimbal fechado/pedal | 42, 44 | 42 |
| Chimbal aberto | 46 | 46 |
| Crash | 49, 57 | 49 |
| Ride | 51, 59 | 51 |
| Crash 2 | 55 | 55 |
| Clap | 39 | 39 |
| Shaker | 54, 69, 70, 82 | 54 |

Notas fora desse mapa são ignoradas. Notas alternativas de um mesmo grupo acionam o mesmo modelo, não novos instrumentos. Note Off não interrompe percussões; CC 120 e CC 123 desligam todas as vozes. O chimbal fechado/pedal abafa as vozes de chimbal aberto em aproximadamente 25–34 ms.

## Tocar pelo teclado do computador

Clique em qualquer parte do plugin para ativá-lo e use as teclas:

| Tecla | A | S | D | F | G | H | J | K | Z | X | C |
|---|---|---|---|---|---|---|---|---|---|---|---|
| Peça | Kick | Snare | Low Tom | High Tom | Closed Hat | Open Hat | Crash | Ride | Crash 2 | Clap | Shaker |

Segurar a tecla não repete o golpe. Alguns DAWs reservam teclas para atalhos; se uma tecla não responder, desative o atalho do DAW ou o "teclado MIDI virtual" dele.

## Presets

Escolha no menu PRESET, no topo do plugin (ou na lista de presets do DAW):

- **Studio Classic**: o som original, equilibrado.
- **Rock Arena**: afinação mais grave, golpe forte e ressonância longa.
- **Jazz Brush**: afinação aguda, golpe suave, ride em destaque.
- **Tight Funk**: curto e seco, caixa e chimbal à frente.

Os presets só ajustam os controles existentes; o motor de som é o mesmo.

## Controles

| Controle | Faixa | Efeito |
|---|---|---|
| TUNING | −12 a +12 semitons | Multiplica as frequências dos modos, de 0,5× a 2×. |
| DECAY | 0,15× a 2,50× | Multiplica a duração física do amortecimento. |
| STRIKE | 0 a 1 | Muda o acoplamento dos modos superiores e a contribuição do ataque/esteira. |
| SENSITIVITY | 0 a 1 | Resposta ao toque. Acima de 0,5 o ataque fica mais imediato (clique de transiente < 3 ms) e golpes leves soam mais presentes; abaixo, a resposta fica mais suave. 0,5 mantém o som original. |
| MASTER | −60 a +6 dB | Ganho geral, suavizado e seguido de saturação suave. |
| LEVEL de cada instrumento | 0 a 1 | Volume relativo, atualizado inclusive nas caudas em execução. |

Afinação, duração e ataque são aplicados **às próximas batidas**; as caudas já iniciadas mantêm sua excitação/amortecimento. Duplo clique nos controles retorna ao padrão. O estado salvo contém os controles; não contém as caudas de áudio ou batidas pendentes.

## Atraso ao tocar (latência)

O plugin não adiciona latência: cada golpe começa na amostra exata do evento MIDI. O atraso que se sente vem principalmente do **tamanho do buffer de áudio da DAW**. Para tocar ao vivo, use um driver ASIO e um buffer de 64–128 amostras (≈1,5–3 ms a 44,1/48 kHz) e suba o **SENSITIVITY** para um ataque mais imediato.

## Modelo físico e limites

O núcleo usa uma expansão modal truncada em 12 ressonadores por voz. As frequências relativas das membranas aproximam as raízes das funções de Bessel de uma membrana circular tensionada; os modos superiores têm maior amortecimento. Pratos usam modos inarmônicos de placas metálicas. A velocidade e a dureza determinam a energia distribuída aos modos. A esteira da caixa é uma aproximação estocástica filtrada, não uma simulação completa de colisões de fios.

Esta é **modelagem física modal aproximada**, não reprodução de gravações nem simulação de elementos finitos de uma bateria específica. Não há simulação completa de sala, pele dupla, pedal, baqueta ou acoplamento entre peças. Modos acima de 45% da taxa de amostragem são omitidos para evitar aliasing modal. O motor aceita taxas de 8 a 192 kHz e não aloca memória nem bloqueia o processamento por amostra. A interação dos pads é assíncrona; cliques repetidos no mesmo pad dentro de um único bloco podem ser agrupados. Para sequenciamento preciso, use MIDI.

## Testes e verificação

`tests/DrumEngineTests.cpp` verifica mapa MIDI, silêncio inicial, som dos oito modelos, velocidade, término das caudas, limite de 32 vozes, abafamento do chimbal, valores extremos, taxas de amostragem e proteção contra entradas inválidas. Os testes usam verificações ativas também em Release; não dependem de `assert`.

O núcleo de síntese foi compilado e testado durante a preparação; os arquivos de processamento/interface passaram por conferência de sintaxe com os headers da revisão exata do JUCE. **A compilação final MSVC/Windows, o carregamento VST3 e a interface em uma DAW Windows precisam ser confirmados pela primeira execução no GitHub e pelo teste na sua DAW.** Não foi executado Windows neste ambiente de preparação.

## Compilação manual opcional no Windows

Requer CMake 3.22+, Visual Studio 2022 com **Desktop development with C++**, Windows SDK e acesso à internet para baixar o JUCE:

```powershell
cmake -S . -B build -G "Visual Studio 17 2022" -A x64 -DRESONANZ_BUILD_PLUGIN=ON -DBUILD_TESTING=ON
cmake --build build --config Release --parallel 2
ctest --test-dir build -C Release --output-on-failure
```

Saída: `build/ResonanzDrums_artefacts/Release/VST3/Resonanz-Drums.vst3`.

O VST3 está deliberadamente limitado a Windows x64; não gera VST2, AU, AAX, aplicação standalone, macOS, Linux, x86 ou ARM64. Para testar apenas o núcleo em outros sistemas, configure `-DRESONANZ_BUILD_PLUGIN=OFF`.

## Licença

Esta entrega é código aberto sob **GNU AGPL v3**, cujo texto está em `LICENSE`. O JUCE 8.0.6 é oferecido sob AGPL v3 ou licença comercial JUCE; as condições dos componentes de terceiros constam em `JUCE_LICENSE.md` e `THIRD_PARTY_NOTICES.md`.

A modalidade aberta **não exige a compra de JUCE**, desde que as obrigações aplicáveis da AGPL sejam cumpridas, inclusive disponibilização do código correspondente ao distribuir versões do plugin. Para uso/distribuição proprietária, consulte a licença comercial JUCE e obtenha os direitos necessários para todo o código envolvido; adquirir JUCE, por si só, não altera a licença deste projeto. Este pacote não concede uma licença proprietária alternativa.

Sem garantia. Antes de distribuir comercialmente, examine também os termos do SDK VST3 e demais dependências na revisão do JUCE utilizada. Nomes e marcas de terceiros pertencem a seus respectivos titulares.

## Teclado de piano na tela

Na parte de baixo do plugin há um teclado de piano (notas 35 a 59, padrão General MIDI). Clique nas teclas para tocar:
Kick C1 (36), Snare D1 (38), Closed Hat F#1 (42), Low Tom G1 (43), Open Hat A#1 (46), High Tom C2 (48), Crash C#2 (49), Ride D#2 (51).
Clicar mais embaixo na tecla toca mais forte. As notas tocadas por um teclado MIDI externo também acendem as teclas na tela.
