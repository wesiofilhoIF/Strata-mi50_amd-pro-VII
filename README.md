# Strata MI50 / Radeon Pro VII — Linux gfx906

Fork experimental do [Strata](https://github.com/Niko1221/Strata), voltado à compatibilidade e às otimizações para **AMD Instinct MI50 e Radeon Pro VII (Vega 20 / gfx906)** no Linux, com foco inicial no CachyOS/Arch Linux.

> **Em desenvolvimento:** a GPU ainda não chegou e este fork não foi testado na placa. Funcionamento, desempenho e estabilidade em gfx906 ainda precisam de validação no hardware real.

## Objetivos

- Fazer o backend HIP/ROCm funcionar em gfx906 e identificar incompatibilidades reais.
- Avaliar patches da comunidade e otimizações Wave64 com testes de correção e desempenho.
- Investigar versões e builds comunitários do ROCm para gfx906, sem substituir automaticamente drivers ou pacotes existentes.
- Manter alterações experimentais rastreáveis e preservar o comportamento upstream sempre que possível.

## Instalação no Linux

**Ainda não há release, instalador ou procedimento de compilação validado para este fork.** Não use instaladores ou binários do upstream esperando receber as modificações deste projeto.

Para obter o código público deste fork:

```bash
gh repo clone wesiofilhoIF/Strata-mi50_amd-pro-VII
cd Strata-mi50_amd-pro-VII
```

Ou, usando Git:

```bash
git clone https://github.com/wesiofilhoIF/Strata-mi50_amd-pro-VII.git
cd Strata-mi50_amd-pro-VII
```

A branch `main` ainda não contém as alterações experimentais preparadas localmente. A referência escolhida para o desenvolvimento inicial é a release upstream **v0.2.29**, commit `3f72fa282604d2405e00a73c928c5076bc0c0df0`. A presença do ROCm ou de um compilador HIP não garante suporte funcional a gfx906: a combinação exata de driver, runtime e bibliotecas precisará ser testada.

## Validação planejada

Quando a placa chegar, a validação começará pela detecção PCI e pelo reconhecimento da GPU como `gfx906` no ROCm. Em seguida serão avaliados compilação HIP, execução do engine e correção dos resultados. As otimizações só serão consideradas eficazes após comparação no hardware real.

## Projeto original e licença

Este projeto é um fork de [Niko1221/Strata](https://github.com/Niko1221/Strata). Consulte o repositório original para a documentação e os créditos do upstream. Código distribuído sob a [licença MIT](LICENSE); componentes e modelos podem ter licenças próprias.
