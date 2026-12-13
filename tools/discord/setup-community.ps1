# Run locally. The bot token is read from a masked prompt and used only for this run.
param([switch]$RoleOrderOnly)

$ErrorActionPreference = 'Stop'
$guildId = '1581042472392335536'
$botId = '1581085683630739508'
$api = 'https://discord.com/api/v10'
$logPath = Join-Path ([IO.Path]::GetTempPath()) 'forager-coop-discord-setup.log'
$topics = [ordered]@{
    'старт' = 'Правила, установка мода и первый запуск кооператива.'
    'новости' = 'Анонсы обновлений, сборок и тестов Forager Co-op Plus.'
    'вопросы' = 'Помощь с установкой и подключением. Укажи версию мода и шаг, на котором возникла проблема.'
    'багрепорты' = 'Сообщи версию мода, способ подключения и шаги для повторения ошибки.'
    'идеи' = 'Предложения по моду и серверу. Расскажи, что хочется улучшить и зачем.'
    'поиск-игроков' = 'Найди компанию для Forager. Укажи время и часовой пояс, сборку и число свободных мест.'
}
$welcomeId = '1581045860358168650'
$lookingForTeamId = '1581046025823584259'

function Write-Status([string]$Message) {
    Write-Host $Message
    Add-Content -LiteralPath $logPath -Value $Message -Encoding UTF8
}

function Invoke-Discord {
    param([string]$Method, [string]$Path, $Body)
    $request = @{
        Uri = "$api$Path"
        Method = $Method
        Headers = $headers
        MaximumRedirection = 0
        TimeoutSec = 20
    }
    if ($null -ne $Body) {
        $request.ContentType = 'application/json; charset=utf-8'
        $request.Body = [Text.Encoding]::UTF8.GetBytes((ConvertTo-Json -InputObject $Body -Depth 6 -Compress))
    }
    for ($attempt = 1; $attempt -le 3; $attempt++) {
        try {
            $result = Invoke-RestMethod @request
            return $result
        }
        catch {
            $response = $_.Exception.Response
            if ($null -eq $response) { throw "Discord API: сбой соединения ($Method $Path)." }
            $status = [int]$response.StatusCode
            if ($status -ne 429 -or $attempt -eq 3) {
                $reason = switch ($status) {
                    401 { 'Токен недействителен. Скопируй актуальный токен из вкладки «Бот».' }
                    403 { 'У бота нет доступа к серверу или нужного права на этом канале.' }
                    404 { 'Discord не нашёл сервер, канал или сообщение.' }
                    default { 'Discord отклонил запрос.' }
                }
                $errorCode = $null
                try { $errorCode = (ConvertFrom-Json $_.ErrorDetails.Message).code } catch { }
                $detail = if ($errorCode -match '^\d+$') { " Код Discord: $errorCode." } else { '' }
                throw "Discord API: HTTP $status ($Method $Path). $reason$detail"
            }
            $retry = 0.0
            try { $retry = [double](ConvertFrom-Json $_.ErrorDetails.Message).retry_after } catch { }
            Start-Sleep -Seconds ([int][Math]::Ceiling([Math]::Max(2, $retry)))
        }
    }
}

function Set-Pinned {
    param([string]$ChannelId, [string]$MessageId)
    $message = Invoke-Discord GET "/channels/$ChannelId/messages/$MessageId"
    if (-not $message.pinned) {
        $null = Invoke-Discord PUT "/channels/$ChannelId/messages/pins/$MessageId"
    }
    $message = Invoke-Discord GET "/channels/$ChannelId/messages/$MessageId"
    if (-not $message.pinned) { throw "Discord не подтвердил закрепление $MessageId." }
}

function Set-ChannelAccess {
    param($Channel, [long]$GuildPermissions, [bool]$CanWrite)
    # View Channel, Read Message History, Send Messages.
    $read = 1024L -bor 65536L
    $send = 2048L
    $overwrite = $Channel.permission_overwrites | Where-Object { $_.type -eq 0 -and $_.id -eq $guildId }
    $allow = [long]$overwrite.allow
    $deny = [long]$overwrite.deny
    $effective = ($GuildPermissions -band (-bnot $deny)) -bor $allow
    $needsRead = ($effective -band $read) -ne $read
    $needsWrite = (($effective -band $send) -ne 0) -ne $CanWrite
    if ($needsRead -or $needsWrite) {
        if ($needsRead) {
            $allow = $allow -bor $read
            $deny = $deny -band (-bnot $read)
        }
        if ($needsWrite) {
            if ($CanWrite) {
                $allow = $allow -bor $send
                $deny = $deny -band (-bnot $send)
            } else {
                $allow = $allow -band (-bnot $send)
                $deny = $deny -bor $send
            }
        }
        $null = Invoke-Discord PUT "/channels/$($Channel.id)/permissions/$guildId" @{
            type = 0; allow = [string]$allow; deny = [string]$deny
        }
        $updated = Invoke-Discord GET "/channels/$($Channel.id)"
        $overwrite = $updated.permission_overwrites | Where-Object { $_.type -eq 0 -and $_.id -eq $guildId }
        $effective = ($GuildPermissions -band (-bnot [long]$overwrite.deny)) -bor [long]$overwrite.allow
    }
    if (($effective -band $read) -ne $read -or ((($effective -band $send) -ne 0) -ne $CanWrite)) {
        throw "Discord: не удалось подтвердить доступ @everyone к #$($Channel.name)."
    }
    $access = if ($CanWrite) { 'чтение и отправка' } else { 'только чтение' }
    Write-Status "Права #$($Channel.name) проверены ($access)."
}

function Set-Guide {
    param([string]$ChannelId, [string]$Heading, [string]$Content, [string]$Nonce)
    $pins = Invoke-Discord GET "/channels/$ChannelId/messages/pins?limit=50"
    $guide = $pins.items.message | Where-Object { $_.author.id -eq $botId -and $_.content.StartsWith($Heading) } |
        Select-Object -First 1
    if (-not $guide) {
        $guide = Invoke-Discord GET "/channels/$ChannelId/messages?limit=50" |
            Where-Object { $_.author.id -eq $botId -and $_.content.StartsWith($Heading) } | Select-Object -First 1
    }
    if (-not $guide) {
        $guide = Invoke-Discord POST "/channels/$ChannelId/messages" @{
            content = $Content; allowed_mentions = @{ parse = @() }; nonce = $Nonce; enforce_nonce = $true
        }
    } elseif ($guide.content -cne $Content) {
        $guide = Invoke-Discord PATCH "/channels/$ChannelId/messages/$($guide.id)" @{
            content = $Content; allowed_mentions = @{ parse = @() }
        }
    }
    Set-Pinned $ChannelId $guide.id
}

function Set-CommunityRoleOrder {
    param($Roles, [string[]]$Names)
    # Convert the order returned by Discord to distinct slots, even when positions are tied.
    $sort = @('position', @{ Expression = { [long]$_.id }; Descending = $true })
    $guildOrder = @($Roles | Where-Object { $_.id -ne $guildId } | Sort-Object -Property $sort)
    $community = @($guildOrder | Where-Object { $_.name -cin $Names })
    if ($community.Count -ne $Names.Count -or ($community | Where-Object { $_.managed -or [long]$_.permissions })) {
        throw 'Discord: не удалось определить порядок ролей оформления.'
    }
    if (($community.name -join ',') -cne ($Names -join ',')) {
        $slots = @(for ($i = 0; $i -lt $guildOrder.Count; $i++) {
            if ($guildOrder[$i].name -cin $Names) { $i + 1 }
        })
        $moves = @(for ($i = 0; $i -lt $Names.Count; $i++) {
            $role = $community | Where-Object { $_.name -ceq $Names[$i] }
            @{ id = $role.id; position = $slots[$i] }
        })
        try {
            $updatedRoles = @(Invoke-Discord PATCH "/guilds/$guildId/roles" $moves)
        } catch {
            if ($_.Exception.Message -notmatch '^Discord API: HTTP 400 ' -or
                ($guildOrder[0..($Names.Count - 1)].name | Where-Object { $_ -cnotin $Names })) { throw }
            # The three labels are at the bottom. Moving each there in reverse order keeps other roles above them.
            for ($i = $Names.Count - 1; $i -ge 0; $i--) {
                $role = $community | Where-Object { $_.name -ceq $Names[$i] }
                $updatedRoles = @(Invoke-Discord PATCH "/guilds/$guildId/roles" @(@{ id = $role.id; position = 1 }))
            }
        }
        $community = @($updatedRoles | Where-Object { $_.name -cin $Names } | Sort-Object -Property $sort)
        if (($community.name -join ',') -cne ($Names -join ',')) {
            throw 'Discord: порядок ролей не подтверждён.'
        }
    }
    Write-Status 'Порядок ролей сверху вниз: Разработчик, Тестировщик, Участник.'
}

Set-Content -LiteralPath $logPath -Value 'Ожидаю ввод токена.' -Encoding UTF8
$secret = Read-Host 'Вставь токен бота из Developer Portal' -AsSecureString
try {
    $token = [Net.NetworkCredential]::new('', $secret).Password.Trim()
    if (-not $token) { throw 'Токен пуст.' }
    $headers = @{ Authorization = "Bot $token"; 'User-Agent' = 'DiscordBot (https://github.com/dertoofficial/forager-coop-plus, 1.0)' }
    $token = $null

    $bot = Invoke-Discord GET '/users/@me'
    if (-not $bot.bot -or $bot.id -ne $botId) { throw 'Введён токен другого бота.' }
    $guild = Invoke-Discord GET "/guilds/$guildId"
    Write-Status "Бот подключён к серверу $($guild.name)."
    $roleColors = [ordered]@{ 'Участник' = 7657118; 'Тестировщик' = 15848303; 'Разработчик' = 7056095 }
    if ($RoleOrderOnly) {
        $roles = @(Invoke-Discord GET "/guilds/$guildId/roles")
        Set-CommunityRoleOrder $roles @($roleColors.Keys)
        return
    }

    $channels = @(Invoke-Discord GET "/guilds/$guildId/channels")
    $byName = @{}
    foreach ($name in $topics.Keys) {
        $match = @($channels | Where-Object { $_.type -eq 0 -and $_.name -ceq $name })
        if ($match.Count -ne 1) { throw "Ожидался один текстовый канал #$name, найдено: $($match.Count)." }
        $byName[$name] = $match[0]
    }
    foreach ($name in $topics.Keys) {
        $channel = $byName[$name]
        if ($channel.topic -cne $topics[$name]) {
            $updated = Invoke-Discord PATCH "/channels/$($channel.id)" @{ topic = $topics[$name] }
            if ($updated.topic -cne $topics[$name]) { throw "Discord не подтвердил тему #$name." }
        }
        Write-Status "Тема #$name готова."
    }

    $ideasId = $byName['идеи'].id
    $ideasHeading = '## 💡 Предложения для Forager Co-op Plus'
    $ideasMessage = Invoke-Discord GET "/channels/$ideasId/messages?limit=25" |
        Where-Object { $_.author.id -eq $botId -and $_.content.StartsWith($ideasHeading) } | Select-Object -First 1
    if (-not $ideasMessage) {
        $ideasMessage = Invoke-Discord POST "/channels/$ideasId/messages" @{
            content = "$ideasHeading`nРасскажи, что хочется добавить или изменить и как это поможет в игре. Если у тебя уже есть пример, приложи его к предложению."
            allowed_mentions = @{ parse = @() }
            nonce = 'coop-plus-ideas-guide'
            enforce_nonce = $true
        }
    }
    Set-Pinned $ideasId $ideasMessage.id
    Set-Pinned ($byName['старт'].id) $welcomeId
    Set-Pinned ($byName['поиск-игроков'].id) $lookingForTeamId
    Write-Status 'Приветствие, поиск напарников и подсказка для предложений закреплены.'

    # Roles are labels only. Moderator privileges can be configured separately for trusted people.
    $roles = @(Invoke-Discord GET "/guilds/$guildId/roles")
    foreach ($roleName in $roleColors.Keys) {
        $found = @($roles | Where-Object { $_.name -ceq $roleName })
        if ($found.Count -gt 1) { throw "Discord: найдено несколько ролей $roleName." }
        $color = $roleColors[$roleName]
        if ($found.Count -eq 0) {
            $null = Invoke-Discord POST "/guilds/$guildId/roles" @{
                name = $roleName; colors = @{ primary_color = $color }; permissions = '0'; mentionable = $false
            }
        } elseif ($found[0].color -ne $color) {
            $null = Invoke-Discord PATCH "/guilds/$guildId/roles/$($found[0].id)" @{
                colors = @{ primary_color = $color }
            }
        }
        Write-Status "Роль $roleName готова."
    }

    $channels = @(Invoke-Discord GET "/guilds/$guildId/channels")
    $categoryName = '💬 СООБЩЕСТВО'
    $categories = @($channels | Where-Object { $_.type -eq 4 -and $_.name -ceq $categoryName })
    if ($categories.Count -gt 1) { throw 'Discord: обнаружено несколько категорий сообщества.' }
    if ($categories.Count -eq 0) {
        $category = Invoke-Discord POST "/guilds/$guildId/channels" @{ name = $categoryName; type = 4 }
    } else { $category = $categories[0] }
    Write-Status "Категория $categoryName готова."

    $newChannels = @(
        @{ name = 'общение'; type = 0; topic = 'Обсуждаем Forager, кооператив и жизнь сообщества.' },
        @{ name = 'скриншоты'; type = 0; topic = 'Делитесь скриншотами, постройками и моментами из игры.' },
        @{ name = 'Общение'; type = 2 }
    )
    foreach ($spec in $newChannels) {
        $found = @($channels | Where-Object { $_.parent_id -eq $category.id -and $_.type -eq $spec.type -and $_.name -ceq $spec.name })
        if ($found.Count -gt 1) { throw "Discord: найдено несколько каналов $($spec.name)." }
        if ($found.Count -eq 0) {
            $body = @{ name = $spec.name; type = $spec.type; parent_id = $category.id }
            if ($spec.topic) { $body.topic = $spec.topic }
            $created = Invoke-Discord POST "/guilds/$guildId/channels" $body
            if (-not $created.id) { throw "Discord: не удалось подтвердить создание канала $($spec.name)." }
        }
        Write-Status "Канал $($spec.name) готов."
    }

    $roles = @(Invoke-Discord GET "/guilds/$guildId/roles")
    $everyone = $roles | Where-Object { $_.id -eq $guildId }
    if (-not $everyone -or ([long]$everyone.permissions -band 8L)) {
        throw 'Discord: не удалось проверить обычный доступ @everyone.'
    }
    try {
        Set-CommunityRoleOrder $roles @($roleColors.Keys)
    } catch {
        $reason = if ($_.Exception.Message -match '^Discord') { $_.Exception.Message } else { 'Ошибка PowerShell при сортировке.' }
        Write-Status "Порядок ролей требует проверки. $reason"
    }

    $channels = @(Invoke-Discord GET "/guilds/$guildId/channels")
    foreach ($name in @('старт','новости','вопросы','багрепорты','идеи','поиск-игроков')) {
        $channel = $channels | Where-Object { $_.id -eq $byName[$name].id }
        Set-ChannelAccess $channel ([long]$everyone.permissions) ($name -notin @('старт','новости'))
    }
    foreach ($name in @('общение','скриншоты')) {
        $channel = $channels | Where-Object { $_.parent_id -eq $category.id -and $_.type -eq 0 -and $_.name -ceq $name }
        Set-ChannelAccess $channel ([long]$everyone.permissions) $true
    }

    $guideHeading = '## 🧭 Как начать играть вместе'
    $guide = @"
$guideHeading

**1. Установка.** Нужен Forager 4.1.9 в Steam на Windows. Скачайте сборку со страницы [релизов](<https://github.com/dertoofficial/forager-coop-plus/releases>) или соберите её по инструкции. В Steam откройте «Управление → Просмотреть локальные файлы» и положите ``version.dll`` рядом с ``Forager.exe`` при закрытой игре. У всех игроков должна быть одинаковая сборка мода.

**2. Подключение.** Хост открывает мир Classic через меню «Кооп» и в мире нажимает **F2**, чтобы пригласить друга через Steam. Для локальной игры используйте список серверов в меню «Кооп» или IP хоста.

**3. Если что-то пошло не так.** Напишите сюда, какая сборка стоит у каждого, кто хост, как подключались и на каком шаге возникла проблема. Воспроизводимые ошибки отправляйте в <#$($byName['багрепорты'].id)>.

[Инструкция на русском](<https://dertoofficial.github.io/forager-coop-plus/ru/#play>) · [English guide](<https://dertoofficial.github.io/forager-coop-plus/#play>)
"@
    Set-Guide $byName['вопросы'].id $guideHeading $guide 'coop-plus-start-guide'
    Write-Status 'Инструкция по установке и подключению закреплена в #вопросы.'
    Write-Status 'Проверка оформления завершена.'
} catch {
    # Only report messages produced by this script. Unexpected errors may contain request details.
    $message = $_.Exception.Message
    if ($message -notmatch '^(Discord|Токен пуст|Введён токен другого бота|Ожидался один текстовый канал)') {
        $message = "Сбой PowerShell на строке $($_.InvocationInfo.ScriptLineNumber)."
    }
    Write-Status "Ошибка: $message"
} finally {
    if ($headers) { $headers.Clear() }
    $token = $null
    $secret.Dispose()
}
