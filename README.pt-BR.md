<div align="center">

# Uma pequena box. Um servidor Linux de verdade.

**Aquário STV-3000 Plus · Amlogic S905W2 · Debian Trixie**

[English](README.md) · [Português](README.pt-BR.md) · [Русский](README.ru.md) · [简体中文](README.zh-CN.md)

<a href="https://www.aquario.com.br/smart-tv-box-stv-3000plus-4k-16gb-android-11/p"><img src="https://t06512.vtexassets.com/arquivos/ids/160015/STV-3000-PLUS-02.png?v=638693729415170000" width="360" alt="Aquário STV-3000 Plus TV box and remote control"></a>

<sub>Foto do produto: Aquário, vinculada ao fabricante. Imagem e marcas pertencem aos titulares. Não é foto da unidade testada.</sub>

</div>

---

## Quero fazer isso na minha TV box. Por onde começo?

**Outra TV box, stick ou modelo? O ponto de partida é o seu aparelho.** Copie o [prompt de pesquisa para outros dispositivos](docs/AI-OTHER-DEVICE.md) e peça resposta em português. A IA pergunta seu modelo e objetivo, cruza projetos no GitHub com fóruns e relatos de falha, verifica recuperação e monta um passo a passo didático com você. Se não houver caminho comprovado, ela deve dizer isso.

## De TV box Android a servidor Debian

Este projeto documenta como uma Aquário STV-3000 Plus virou um pequeno servidor Debian: Wi-Fi W1 funcional, boot direto pela eMMC, escala de frequência da CPU e mecanismos de recuperação.

**Comece aqui:** [Processo completo, em inglês](docs/PROCESS.md) · [Prompt separado para IA](docs/AI-PROMPT.md) · [Contribuições publicadas](README.md#published-contributions)

> **Escopo:** estudo técnico e fluxo guiado. Não é distribuição Linux nem instalador universal. Não distribuímos imagem de disco pronta, firmware, credenciais ou backups privados. Incluímos fontes selecionados da integração; não é um kit completo de boot.

## O que conseguimos

| Área | Ponto de partida | Resultado na unidade testada |
| :--- | :--- | :--- |
| Boot | Cerca de 87 segundos, sistema em pendrive genérico | Cerca de 14 segundos, sistema na eMMC |
| Armazenamento | Cerca de 1,7 MB/s de gravação no pendrive | Cerca de 62 MB/s gravando e 158 MB/s lendo na eMMC |
| Wi-Fi | W1 dependia de driver externo do fabricante | Integração com Linux 6.18; cerca de 8–19 MB/s conforme o rádio |
| CPU | Fixa em 1512 MHz | Escala de frequência com provedor externo de clock do S4 |
| Recuperação | Investigação manual após falhas | Journal persistente, watchdog e recuperação de driver conhecido como funcional |

Medições históricas de **uma unidade**, com mudanças de armazenamento e configuração entre etapas. Não são comparação controlada, garantia nem testes novos das correções isoladas.

## Caminho para quem quer reproduzir

1. **Identifique a placa.** Confira Wi-Fi, armazenamento, DTB e regulador. Ter S905W2 não significa ter a mesma placa.
2. **Prepare a recuperação.** Preserve Android, bootloader e ambiente. Teste boot por mídia removível e confira backups antes de gravar internamente.
3. **Inicie o Debian pela mídia removível.** Use a versão correspondente do devmfc.
4. **Faça o W1 funcionar.** Separe compatibilidade do kernel das duas correções de código. Mantenha a configuração RF local.
5. **Valide CPU e armazenamento separadamente.** Comece conservador e mude uma variável por vez.
6. **Migre para a eMMC somente depois.** Layout e procedimento dependem da placa.
7. **Registre evidências.** Versões, hashes, logs, temperatura e duração dos testes. Consulte o [relato técnico](docs/PROCESS.md).

<details>
<summary><strong>Por que não disponibilizar uma imagem pronta?</strong></summary>

Uma imagem da unidade pode conter senha de rede, chaves SSH, identidade do sistema e dados de aplicativos. A redistribuição dos arquivos RF também exige verificar permissões. Publicamos o processo e os links das correções reproduzíveis.

</details>

<details>
<summary><strong>Serve em outra TV box S905W2?</strong></summary>

Como referência de pesquisa. Valide revisão da placa, GPIOs, regulador, firmware e partições. Nunca copie offsets da eMMC, DTBs ou overclock apenas pelo nome do processador.

</details>

<details>
<summary><strong>E os 1,956 GHz?</strong></summary>

São experimentais. Um teste atingiu 80 °C em dois minutos; houve depois uma queda sem causa esclarecida. Em 2004 MHz a unidade travou. Comece com os pontos de operação de fábrica, no máximo 1800 MHz nesta referência. Isso não garante estabilidade em outras placas.

</details>

## Dois caminhos de leitura

- **Pessoa:** [processo, decisões e limitações](docs/PROCESS.md), em inglês.
- **IA:** [prompt pronto para copiar](docs/AI-PROMPT.md). Peça resposta em português; o prompt exige identificação, backup, validação gradual e condições de parada.
- **Fontes disponíveis:** [fixes isolados do W1, patch completo para Linux 6.18, módulo de clock S4 e DTS da placa](docs/FIXES.md). Sem firmware, módulos prontos ou instalador da eMMC. O DTS de cpufreq contém frequências experimentais; leia os limites antes de usar.

## Contribuições e créditos

Publicamos o [PR #4 no CoreELEC](https://github.com/CoreELEC/w1-aml/pull/4), enviado como rascunho; o [relato #1 no Moxnatiy](https://github.com/Moxnatiy/tvbox-wifi-fix/issues/1); e a [discussão #269 no devmfc](https://github.com/devmfc/debian-on-amlogic/discussions/269). Consulte os links para o estado atual. As correções isoladas ainda precisam de validação em hardware.

Créditos: [devmfc](https://github.com/devmfc/debian-on-amlogic), [CoreELEC/Amlogic](https://github.com/CoreELEC/w1-aml), [Moxnatiy](https://github.com/Moxnatiy/tvbox-wifi-fix) e [LibreELEC](https://github.com/LibreELEC/LibreELEC.tv), incluindo Christian Hewitt e Martin Blumenstingl. Projeto independente, sem vínculo oficial com a Aquário.

Documentação original sob [CC BY 4.0](LICENSE). Código externo, fotografias, firmware e marcas mantêm suas próprias licenças e direitos.

**Para contribuir:** abra uma issue com modelo/revisão, kernel, passos de reprodução e logs sem dados pessoais. Remova SSIDs, MACs, números de série, IPs públicos e tokens. Separe resultado observado de hipótese.
