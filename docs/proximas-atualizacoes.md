# Próximas Atualizações

Este documento descreve as próximas atualizações planeadas para o projeto WeatherSolution, com os objetivos, o âmbito de cada alteração, e as implicações técnicas em cada componente.

## 1. Seleção de redes Wi-Fi na app WeatherConfig

### Objetivo

Na app Android de configuração (`AppWeatherSolutionConfig`), o campo "Rede" (SSID) passa a mostrar a lista de redes Wi-Fi detetáveis no momento, permitindo ao utilizador selecionar uma rede da lista. A possibilidade de escrever manualmente o nome da rede mantém-se, para os casos em que a rede não esteja visível (por exemplo, redes ocultas).

### Âmbito da alteração

| Componente | Alteração |
|---|---|
| App Android | Ecrã de configuração ganha um botão "Procurar redes", que lista as redes detetáveis. O campo SSID passa a ser um dropdown editável (permite selecionar ou escrever). |
| Permissões Android | A app passa a pedir as permissões de localização (`ACCESS_FINE_LOCATION`), porque o Android exige essa permissão para listar redes Wi-Fi. A permissão já está no manifesto, mas passa a ser usada em runtime. |
| ESP32 | Sem alterações. O dispositivo continua a receber o SSID como string no JSON de configuração. |

### Considerações técnicas

- A API `WifiManager.getScanResults()` do Android devolve a lista de redes detetáveis.
- O utilizador continua a poder escrever o nome manualmente, para redes ocultas ou fora de alcance.
- A seleção de uma rede da lista preenche automaticamente o campo SSID, mas a password continua a ser escrita manualmente.

---

## 2. Sistema de alertas de temperatura

### Objetivo

O dispositivo passa a enviar alertas quando a temperatura ultrapassa um limite configurável. O alerta pode ser configurado através da app web (`WeatherWebApp`) ou da app Android (`AppWeatherSolutionConfig`).

### Âmbito da alteração

Esta atualização afeta **quase todos os componentes** do sistema.

| Componente | Alteração |
|---|---|
| Base de dados | Nova tabela `Alerts`, com o dispositivo, o tipo de alerta, o valor, o limite configurado, e a data/hora. Nova coluna na tabela `Devices` para o limite de temperatura configurado (`AlertTemperatureThreshold`). |
| API | Novo endpoint para configurar o limite (`PUT /api/admin/devices/{id}/alert-threshold`). Novo endpoint para o dispositivo enviar alertas (`POST /api/device/alert`). Novo endpoint para o admin consultar o histórico de alertas (`GET /api/admin/alerts`). |
| ESP32 | O dispositivo passa a comparar cada leitura com o limite configurado. Se ultrapassar, envia um alerta via HTTP para a API (`POST /api/device/alert`). O limite é recebido no polling de configuração (`/api/device/config`), juntamente com a API Key. |
| App web (MVC) | Nova secção no dashboard do admin para configurar o limite de temperatura de cada dispositivo, e para consultar o histórico de alertas. |
| App Android | O formulário de configuração ganha um campo para o limite de temperatura (`alertTemperature`), que é incluído no JSON enviado ao ESP32. |
| MQTT | Opcional: o alerta pode também ser publicado num tópico MQTT (`devices/{id}/alerts`), para notificações em tempo real. |

### Fluxo do alerta

1. O admin configura o limite de temperatura (ex: 30 °C) na app web ou na app Android.
2. O limite é guardado na base de dados (na tabela `Devices`).
3. O ESP32 recebe o limite no polling de configuração (`/api/device/config`), ou no JSON da app Android.
4. O ESP32 guarda o limite na NVS.
5. Em cada leitura horária, o ESP32 compara a temperatura com o limite.
6. Se ultrapassar, envia um alerta para a API (`POST /api/device/alert`), com a temperatura e o limite.
7. A API guarda o alerta na tabela `Alerts`.
8. O admin vê o alerta no dashboard.

### Considerações técnicas

- O limite de temperatura é **por dispositivo**, não global.
- O alerta é enviado **uma vez por leitura** que ultrapasse o limite, para evitar spam.
- O histórico de alertas deve ter retenção configurável (ex: 90 dias), para não crescer indefinidamente.
- O alerta pode ser enviado também por MQTT, para notificações em tempo real no dashboard.

---

## 3. Gestão de tokens de clientes externos

### Objetivo

Na app web (`WeatherWebApp`), o admin passa a poder gerir os tokens dos clientes externos: definir a duração do token (data limite), e desativar o cliente antes do prazo terminar.

### Âmbito da alteração

| Componente | Alteração |
|---|---|
| Base de dados | Nova tabela `ExternalClientTokens`, com o cliente (UserId), o token (hash), a data de emissão, a data de expiração, e o estado (ativo/revogado). |
| API | O endpoint `/api/auth/login/external` passa a consultar a tabela `ExternalClientTokens` para validar o token. Novo endpoint para o admin criar um token com duração personalizada (`POST /api/admin/external-clients/{userId}/token`). Novo endpoint para revogar um token (`DELETE /api/admin/external-clients/{userId}/token`). |
| App web (MVC) | Nova secção no dashboard do admin para gerir os clientes externos: lista de clientes, data de expiração do token, botão para revogar, e formulário para criar um novo token com duração personalizada. |
| App Android | Sem alterações. A app de configuração do ESP32 não lida com tokens de clientes externos. |
| ESP32 | Sem alterações. O dispositivo usa API Key, não JWT. |

### Fluxo de gestão de token

1. O admin cria um cliente externo (já existe, via `/api/auth/create-external`).
2. O admin define a duração do token (ex: 30 dias, 90 dias, ou uma data específica).
3. A API gera o token, guarda o hash na tabela `ExternalClientTokens`, e devolve o token em claro **uma única vez** ao admin.
4. O cliente externo usa o token para se autenticar nos pedidos à API.
5. Se o admin quiser revogar o token antes do prazo, clica em "Revogar" no dashboard. A API marca o token como revogado, e os pedidos seguintes com esse token são rejeitados com `401`.
6. Quando o token expira (data limite), a API rejeita automaticamente os pedidos com esse token.

### Considerações técnicas

- O token é guardado como hash (BCrypt ou SHA256), nunca em claro.
- O token em claro é mostrado ao admin **uma única vez**, no momento da criação.
- A revogação é imediata: o token deixa de ser aceite assim que o admin clica em "Revogar".
- O token JWT atual tem uma validade fixa (60 minutos, definida no `appsettings.json`). Esta atualização substitui essa validade fixa por uma validade configurável por cliente.
- O mecanismo de refresh token não está incluído nesta atualização. Se o token expirar, o cliente tem de fazer login novamente.

---

## Resumo das prioridades

| Atualização | Complexidade | Componentes afetados |
|---|---|---|
| Seleção de redes Wi-Fi na app Android | Baixa | App Android |
| Sistema de alertas de temperatura | Alta | Base de dados, API, ESP32, app web, app Android |
| Gestão de tokens de clientes externos | Média | Base de dados, API, app web |

A atualização dos alertas é a mais complexa, porque afeta quase todos os componentes. A seleção de redes Wi-Fi é a mais simples, e pode ser feita primeiro. A gestão de tokens é intermédia, e pode ser feita em paralelo com os alertas, porque os dois não se sobrepõem.