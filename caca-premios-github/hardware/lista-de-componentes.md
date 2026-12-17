# Lista de componentes — Caça-Prêmios

Esta lista descreve os componentes e as ligações do protótipo físico conforme o firmware enviado e as informações confirmadas para a montagem.

## Componentes

| Componente | Quantidade | Função / observações |
|---|---:|---|
| Arduino Uno R3 | 1 | Controla o sorteio e os estados do jogo. |
| Display LCD 16x2 com módulo I2C (PCF8574) | 1 | Exibe a tela inicial, a animação e o resultado. Endereço configurado no código: `0x27` (alternativa possível: `0x3F`). |
| Botão push button | 2 | Um botão para Girar e outro para Reiniciar. |
| Buzzer passivo | 1 | Permite modular frequências com `tone()` para os efeitos sonoros. |
| Protoboard | 1 | Apoio para as conexões. |
| Jumpers | Conforme a montagem | Realizam as ligações entre os componentes. |
| Alimentação | 1 conjunto | A documentação descreve bateria de 9 V ligada ao Vin; conferir a montagem final antes de publicar como especificação definitiva. |
| Estrutura de suporte e rolos decorativos | 1 conjunto | Estrutura física do brinquedo; os rolos decorativos giram manualmente. |

## Ligações

| Componente | Pino do Arduino | Observação |
|---|---|---|
| LCD SDA | A4 | Comunicação I2C. |
| LCD SCL | A5 | Comunicação I2C. |
| LCD VCC / GND | 5V / GND | Alimentação do módulo. |
| Botão Girar | D3 | `INPUT_PULLUP`; outro terminal no GND. |
| Botão Reiniciar | D2 | `INPUT_PULLUP`; outro terminal no GND. |
| Buzzer passivo | D6 | Outro terminal no GND. |
| Entrada para semente aleatória | A0 | Mantida desconectada no projeto para leitura de ruído. |

## Observações

- O buzzer utilizado no protótipo é **passivo**, não ativo. Essa informação foi confirmada para a versão física e é compatível com o uso de `tone()` no firmware.
- Os documentos acadêmicos originais podem conter uma referência anterior a buzzer ativo na lista de materiais. Eles foram preservados como registros históricos; esta lista registra a informação corrigida da montagem efetiva.
- O custo individual do buzzer passivo não foi confirmado nesta organização e, por isso, não foi inventado.
- Antes de publicar fotos e vídeos com integrantes identificáveis, confirme que todos autorizam a divulgação.
