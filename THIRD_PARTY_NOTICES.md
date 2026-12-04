# Avisos de componentes de terceiros

## Código original Resonanz-Drums

Código original desta entrega: GNU Affero General Public License, versão 3 (AGPL-3.0-only). Consulte LICENSE. A licença aplica-se ao código e aos arquivos originais fornecidos neste pacote.

## JUCE

- Projeto: https://github.com/juce-framework/JUCE
- Versão: 8.0.6
- Revisão fixada: 51a8a6d7aeae7326956d747737ccf1575e61e209
- Licença: AGPL v3 ou licença comercial JUCE 8.
- Aviso original: JUCE_LICENSE.md, copiado da revisão acima.

O JUCE não está incorporado neste ZIP: é baixado pelo CMake durante a compilação. Preserve os avisos das dependências aplicáveis ao redistribuir o plugin e disponibilize o código correspondente conforme a licença utilizada.

## Steinberg VST3 SDK

O SDK usado é o incluído na revisão JUCE acima. Seus próprios textos de licença e avisos ficam em:
`build/_deps/juce-src/modules/juce_audio_processors/format_types/VST3_SDK/`.

O aviso do JUCE 8.0.6 identifica esta cópia como licenciada sob licença proprietária Steinberg VST3 / GPL v3. Esta entrega utiliza a alternativa aberta compatível com a AGPL. Não afirma que licenças de revisões posteriores do SDK se aplicam retroativamente a esta cópia.

VST é uma marca da Steinberg Media Technologies GmbH.

## Outros componentes

Módulos JUCE podem incluir código de terceiros para fontes, imagens, compressão e outras funções. Consulte JUCE_LICENSE.md e os textos de licença nos diretórios dos módulos efetivamente compilados. A atribuição acima não substitui esses textos.
