# Strata MI50 / Radeon Pro VII

Fork experimental do [Strata](https://github.com/Niko1221/Strata) para investigar compatibilidade e otimizações de inferência local em GPUs AMD **Instinct MI50** e **Radeon Pro VII**, baseadas em Vega 20 / `gfx906`.

## Estado atual

- **Linux / CachyOS / Arch:** plataforma alvo.
- **Windows:** fora de escopo.
- **MI50 / Pro VII:** ainda não foi testada neste fork. A placa foi comprada e será verificada quando chegar.
- **Resultados:** não há benchmark, compilação final validada nem prova de funcionamento publicada.
- **Branch `main`:** contém este README e o código upstream; alterações experimentais locais ainda não foram publicadas.

Nada neste repositório deve ser interpretado como uma instalação pronta ou uma garantia de desempenho.

## Objetivo

O objetivo é transformar o suporte a `gfx906` em um caminho verificável:

1. Detectar a placa no Linux e confirmar que o ROCm a reconhece como `gfx906`.
2. Compilar o engine com o backend HIP/compat de `gfx906`.
3. Executar o engine diretamente em um teste curto.
4. Verificar correção numérica e ausência de falhas de memória.
5. Medir mudanças reais de desempenho antes de recomendar qualquer otimização.

A prioridade é fazer a placa funcionar. Aumentos de velocidade entram depois da validação.

## Base do projeto

O desenvolvimento inicial usa a release upstream **v0.2.29**, identificada pelo commit:

```text
3f72fa282604d2405e00a73c928c5076bc0c0df0
```

O fork preserva a licença MIT e os créditos do projeto original. Modelos e componentes externos podem ter condições próprias.

## Como obter o código

No Linux, com `gh`:

```bash
gh repo clone wesiofilhoIF/Strata-mi50_amd-pro-VII
cd Strata-mi50_amd-pro-VII
```

Com `git`:

```bash
git clone https://github.com/wesiofilhoIF/Strata-mi50_amd-pro-VII.git
cd Strata-mi50_amd-pro-VII
```

Não há release própria, instalador, AppImage ou pacote validado para este fork. Instaladores upstream não instalam as mudanças deste projeto e não devem ser usados como prova de compatibilidade com a MI50.

## Diagnóstico inicial da GPU

Quando a placa estiver conectada, verifique primeiro o que o sistema vê:

```bash
lspci -nn | grep -Ei '1002:66a1|1002:66af|1002:66a0|vega|instinct|mi50|radeon vii'
ls -l /dev/kfd /dev/dri/renderD* 2>/dev/null
rocminfo | grep -E 'Marketing Name|Name:[[:space:]]+gfx|Uuid|Device Type'
```

O sistema está pronto para o primeiro teste quando `rocminfo` mostrar uma GPU do tipo `gfx906` e seu UUID. Esse UUID será usado para isolar a MI50 de outras GPUs presentes.

## Compilação prevista

O comando de referência para o código na branch de desenvolvimento é:

```bash
cmake -S engine -B build/gfx906 -G Ninja \
  -DCMAKE_BUILD_TYPE=Release \
  -DSTRATA_HIP_GFX906=ON \
  -DCMAKE_HIP_ARCHITECTURES=gfx906 \
  -DSTRATA_GEOMETRY=q4_lite \
  -DSTRATA_BUILD_TESTS=OFF

cmake --build build/gfx906 -j "$(nproc)"
```

Este é um plano de compilação, não um resultado validado. O nome e a localização do executável precisam ser confirmados no código da branch publicada.

## Isolamento da GPU

Antes de executar o engine, a MI50 deve ser selecionada por identidade, não pelo índice PCI:

```bash
export ROCR_VISIBLE_DEVICES='<UUID_DA_MI50>'
```

Depois, confirme que apenas a MI50 aparece no processo. Isso evita que outra placa seja escolhida por acidente após reinício, atualização de kernel ou troca de slot.

## Correção e desempenho

Alterações experimentais devem entrar como opções desligadas por padrão. Para cada mudança, o teste precisa registrar:

- commits e versões do engine, ROCm, LLVM e bibliotecas;
- GPU visível, UUID e arquitetura real;
- argumentos e variáveis recebidos pelo engine;
- modelo e arquivos de peso realmente usados;
- presença ou ausência de erros, NaN,Inf e corrupção;
- tempo de processamento e geração medidos separately;
- comparação repetida com a versão de referência.

Um ganho de microkernel não significa ganho no resultado final. Uma mudança só será aceita quando preservar a correção e melhorar o cenário medido na própria MI50.

## Estado das mudanças

Alterações preparadas localmente incluem:

- correção da configuração CMake para builds `STRATA_HIP_GFX906=ON`;
- mapeamento de símbolos HIP ausentes e caminho de fallback FP16 com rocBLAS;
- opção `STRATA_MMVQ_WAVE_R` para operações MMVQ multirow em Wave64;
- script de inventário read-only para diagnosticar PCI, ROCm e LEDs de GPU.

Essas alterações ainda precisam ser publicadas em uma branch e validadas na placa. Não devem ser consideradas uma versão estável.

## Créditos

Fork de [Niko1221/Strata](https://github.com/Niko1221/Strata). O README original foi substituído para manter este repositório focado em Linux e `gfx906`. Consulte a [licença MIT](LICENSE) e os materiais do upstream para créditos completos.
