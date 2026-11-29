# Manual de Manutenção e Operação — WeatherSolution

Este documento assume que não tens experiência com Docker. Cada operação tem os comandos completos e exemplos do que vais ver no ecrã. Todos os comandos são executados no servidor, via SSH, a partir da pasta `/opt/weather`, exceto quando indicado.

---

## 1. Comandos do dia a dia (Docker)

Antes de qualquer operação, entra na pasta do projeto:

```bash
cd /opt/weather
```

### Ver o estado dos contentores

```bash
sudo docker compose ps
```

**Exemplo de resposta (tudo bem):**

```
NAME                STATUS
weather-api         Up 2 hours
weather-mysql       Up 2 hours (healthy)
weather-mosquitto   Up 2 hours
weather-nginx       Up 2 hours
weather-webapp      Up 2 hours
```

Se algum estiver `Restarting` ou `Exited`, vê os logs desse serviço.

### Ver os logs de um serviço

```bash
sudo docker compose logs api --tail 50
sudo docker compose logs webapp --tail 50
sudo docker compose logs mysql --tail 50
sudo docker compose logs mosquitto --tail 50
sudo docker compose logs nginx --tail 50
```

Para ver em tempo real (sai com `Ctrl+C`):

```bash
sudo docker compose logs -f api
```

### Reiniciar um serviço específico

```bash
sudo docker compose restart api
```

### Parar tudo

```bash
sudo docker compose down
```

### Voltar a arrancar tudo

```bash
sudo docker compose up -d
```

O `-d` significa "em background". Sem ele, os contentores param quando fechas o terminal.

---

## 2. Atualizar o código (após alterações no PC)

Quando fizeres alterações no código, no PC:

```powershell
# No Package Manager Console do Visual Studio, na pasta do repositório
git add .
git commit -m "Descrição da alteração"
git push origin dev
```

No servidor:

```bash
cd /opt/weather
git pull origin dev
```

Se a alteração foi **apenas na documentação** (`docs/`), não precisas de fazer mais nada.

Se a alteração foi **na API ou na WebApp** (código C#), tens de reconstruir as imagens:

```bash
sudo docker compose up -d --build api webapp
```

**Exemplo de resposta:**

```
[+] Building 45.2s (18/18) FINISHED
 ✔ Image weather-api Built
 ✔ Image weather-webapp Built
 ✔ Container weather-api Started
 ✔ Container weather-webapp Started
```

Se a alteração foi **no `docker-compose.yml`** (portas, variáveis, etc.):

```bash
sudo docker compose up -d
```

Se a alteração foi **no ESP32** (sketch), gravas no Arduino IDE. O servidor não é afetado.

---

## 3. Editar ficheiros no servidor (com `nano`)

Para editar qualquer ficheiro de configuração, usas o `nano`. A sintaxe é:

```bash
sudo nano /caminho/para/o/ficheiro
```

**Exemplo — editar o `docker-compose.yml`:**

```bash
sudo nano /opt/weather/docker-compose.yml
```

**Dentro do nano:**

1. Usa as setas para navegar.
2. Edita o texto normalmente.
3. Para **gravar**: `Ctrl+O`, depois `Enter`.
4. Para **sair**: `Ctrl+X`.

**Exemplo — editar o `mosquitto.conf`:**

```bash
sudo nano /opt/weather/mosquitto/config/mosquitto.conf
```

**Exemplo — editar o `.env` (passwords):**

```bash
sudo nano /opt/weather/.env
```

Depois de editar o `.env` ou o `docker-compose.yml`, aplica as alterações:

```bash
sudo docker compose up -d
```

Se editares o `mosquitto.conf` ou o `passwd.txt`, reinicia o Mosquitto:

```bash
sudo docker compose restart mosquitto
```

Se editares a configuração do Nginx (`/opt/weather/nginx/conf.d/default.conf`), reinicia o Nginx:

```bash
sudo docker compose restart nginx
```

**Antes de reiniciar o Nginx, testa a configuração:**

```bash
sudo docker compose exec nginx nginx -t
```

**Exemplo de resposta (OK):**

```
nginx: configuration file /etc/nginx/nginx.conf test is successful
```

---

## 4. Mudar o endereço web (domínio)

Se um dia quiseres mudar de `ritoluis.duckdns.org` para outro domínio (ex: `weather.omeudominio.com`), tens de alterar **três sítios**.

### 4.1 Atualizar o script do DuckDNS (se aplicável)

Se o novo domínio for também DuckDNS, edita o script:

```bash
sudo nano /opt/weather/duckdns-update.sh
```

Altera a linha `DOMAIN="ritoluis"` para o novo subdomínio. Se for um domínio próprio (não DuckDNS), podes desativar o script no cron:

```bash
crontab -e
```

Remove (ou comenta com `#`) a linha do `duckdns-update.sh`.

### 4.2 Atualizar a configuração do Nginx

```bash
sudo nano /opt/weather/nginx/conf.d/default.conf
```

Substitui **todas** as ocorrências de `ritoluis.duckdns.org` pelo novo domínio. Há duas secções no ficheiro: o `server` da porta 80 e o `server` da porta 443.

Guarda (`Ctrl+O`, `Enter`, `Ctrl+X`).

### 4.3 Emitir o novo certificado Let's Encrypt

**Antes de emitir**, o novo domínio tem de estar a apontar para o IP público do servidor. Se for DuckDNS, atualiza o IP no site do DuckDNS. Se for um domínio próprio, cria o registo DNS tipo A.

Depois, no servidor:

```bash
cd /opt/weather
sudo docker compose run --rm --entrypoint certbot certbot certonly --webroot \
  --webroot-path=/var/www/certbot \
  -d weather.omeudominio.com \
  --email luis.rito.1978@gmail.com \
  --agree-tos --no-eff-email
```

**Exemplo de resposta (OK):**

```
Successfully received certificate.
Certificate is saved at: /etc/letsencrypt/live/weather.omeudominio.com/fullchain.pem
```

### 4.4 Atualizar o script de renovação

```bash
sudo nano /opt/weather/renew-cert.sh
```

Não precisas de alterar nada — o Certbot sabe qual é o domínio pelo certificado emitido. Mas confirma que o script continua a funcionar:

```bash
sudo /opt/weather/renew-cert.sh
```

### 4.5 Atualizar o ESP32

No sketch do ESP32, altera `DEFAULT_MQTT_SERVER` e `DEFAULT_API_HOST` para o novo domínio. Grava no Arduino IDE.

### 4.6 Atualizar o port forwarding (se o IP do servidor mudou)

Se o servidor tiver um IP interno diferente, tens de alterar as regras no router. Se o IP for o mesmo (`192.168.1.86`), não precisas de mexer.

---

## 5. Mudar para outro servidor

### 5.1 No servidor antigo — parar tudo e compactar

```bash
cd /opt/weather
sudo docker compose down
```

Isto para os contentores, mas **não apaga** os dados (estão nas pastas `mysql/data`, `certbot/conf`, etc.).

Cria um arquivo com tudo (código + dados + certificados):

```bash
cd /opt
sudo tar czf weather-completo.tar.gz weather/
```

O ficheiro `weather-completo.tar.gz` fica em `/opt/`.

### 5.2 Copiar para o novo servidor

No teu PC (ou no servidor antigo), usa `scp`:

```bash
scp /opt/weather-completo.tar.gz luis@NOVO_IP:/opt/
```

**Exemplo de resposta:**

```
weather-completo.tar.gz    100%  250MB  12.5MB/s   00:20
```

### 5.3 No novo servidor — extrair e arrancar

```bash
cd /opt
sudo tar xzf weather-completo.tar.gz
cd /opt/weather
sudo docker compose up -d
```

**Verifica que tudo arrancou:**

```bash
sudo docker compose ps
```

### 5.4 No novo servidor — ajustar o que mudou

Se o IP interno do novo servidor for diferente, tens de atualizar o port forwarding no router para apontar para o novo IP.

Se o domínio for o mesmo (DuckDNS), o script `duckdns-update.sh` vai atualizar o IP automaticamente em 5 minutos. Se quiseres forçar:

```bash
sudo /opt/weather/duckdns-update.sh
```

**Verifica o certificado:**

```bash
cd /opt/weather
sudo docker compose run --rm --entrypoint certbot certbot certificates
```

**Exemplo de resposta (OK):**

```
Certificate Name: ritoluis.duckdns.org
  Expiry Date: 2027-01-16 (VALID: 60 days)
```

### 5.5 Verificação final

No browser, acede a `https://ritoluis.duckdns.org` e confirma que a app MVC abre e o login funciona.

---

## 6. Certificado HTTPS — verificação e renovação

### Ver a validade do certificado

```bash
cd /opt/weather
sudo docker compose run --rm --entrypoint certbot certbot certificates
```

**Exemplo de resposta:**

```
Certificate Name: ritoluis.duckdns.org
  Expiry Date: 2027-01-16 (VALID: 88 days)
```

### Testar a renovação automática (sem renovar)

```bash
sudo certbot renew --dry-run
```

Se o Certbot não estiver instalado no host (só no contentor), usa:

```bash
cd /opt/weather
sudo docker compose run --rm --entrypoint certbot certbot renew --dry-run
```

**Exemplo de resposta (OK):**

```
Congratulations, all simulated renewals succeeded
```

### Forçar uma renovação manual (se necessário)

```bash
cd /opt/weather
sudo docker compose run --rm --entrypoint certbot certbot renew --force-renewal
sudo docker compose restart nginx
```

---

## 7. Backup e restauro da base de dados

### Fazer um backup manual

```bash
cd /opt/weather
sudo docker compose exec -T mysql mysqldump --no-tablespaces \
  -u WeatherSolution -p"$(grep MYSQL_PASSWORD .env | cut -d= -f2)" WeatherDb \
  | gzip > /opt/weather/backups/manual_$(date +%Y%m%d).sql.gz
```

**Verificar que o ficheiro foi criado:**

```bash
ls -lh /opt/weather/backups/
```

### Restaurar um backup

**Atenção**: isto substitui os dados atuais.

```bash
cd /opt/weather
sudo docker compose stop api webapp
sudo docker compose exec -T mysql mysql -u WeatherSolution \
  -p"$(grep MYSQL_PASSWORD .env | cut -d= -f2)" WeatherDb \
  < /opt/weather/backups/manual_20261117.sql.gz
```

Se o ficheiro estiver comprimido (`.gz`), descomprime primeiro:

```bash
gunzip -c /opt/weather/backups/manual_20261117.sql.gz | \
sudo docker compose exec -T mysql mysql -u WeatherSolution \
  -p"$(grep MYSQL_PASSWORD .env | cut -d= -f2)" WeatherDb
```

**Confirma que os dispositivos voltaram:**

```bash
sudo docker compose exec mysql mysql -u WeatherSolution \
  -p"$(grep MYSQL_PASSWORD .env | cut -d= -f2)" \
  -e "SELECT Id, Name FROM WeatherDb.devices;"
```

Volta a arrancar a API e a WebApp:

```bash
sudo docker compose start api webapp
```

---

## 8. Problemas comuns e soluções rápidas

| Sintoma | O que verificar | Comando |
|---|---|---|
| Site não abre | Nginx está a correr? | `sudo docker compose ps nginx` |
| Erro 502 | API/WebApp estão a correr? | `sudo docker compose ps api webapp` |
| Login falha | Logs da API | `sudo docker compose logs api --tail 30` |
| MQTT não liga | Password do broker correta? | `sudo docker compose logs mosquitto --tail 30` |
| ESP32 não liga ao MQTT | Logs do Monitor Série do Arduino | — |
| Base de dados não arranca | Logs do MySQL | `sudo docker compose logs mysql --tail 30` |
| Certificado expirado | Ver validade | `sudo docker compose run --rm --entrypoint certbot certbot certificates` |
| DuckDNS com IP errado | Forçar atualização | `sudo /opt/weather/duckdns-update.sh` |

---

## 9. Estrutura de pastas (referência)

```
/opt/weather/
├── docker-compose.yml          ← definição dos serviços
├── .env                        ← passwords (NÃO vai para o Git)
├── backup-db.sh                ← script de backup
├── renew-cert.sh               ← script de renovação do certificado
├── duckdns-update.sh           ← script de atualização do DuckDNS
├── backups/                    ← backups da base de dados
├── mysql/data/                 ← dados do MySQL
├── mosquitto/config/           ← mosquitto.conf e passwd.txt
├── certbot/conf/               ← certificados Let's Encrypt
├── nginx/conf.d/               ← configuração do Nginx
├── WeatherApi/                 ← código da API
├── WeatherWebApp/              ← código da WebApp
└── docs/                       ← documentação
```

---

## 10. Regras de ouro

1. **Antes de mexer em qualquer ficheiro de configuração, faz uma cópia:**

```bash
sudo cp /opt/weather/docker-compose.yml /opt/weather/docker-compose.yml.bak
```

2. **Sempre que alterares o `.env` ou o `docker-compose.yml`, aplica com `sudo docker compose up -d`.**

3. **Sempre que alterares o `mosquitto.conf` ou o `passwd.txt`, reinicia o Mosquitto.**

4. **Sempre que alterares o `nginx.conf`, testa com `nginx -t` antes de reiniciar.**

5. **Nunca apagues a pasta `mysql/data` sem antes fazeres backup.**

6. **O ficheiro `.env` contém passwords. Nunca o coloques no Git.**

7. **O ficheiro `passwd.txt` do Mosquitto contém hashes. Nunca o coloques no Git.**