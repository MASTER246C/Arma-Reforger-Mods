[CmdletBinding()]
param(
    [Parameter()]
    [string]$ProjectRoot
)

$ErrorActionPreference = 'Stop'

if ([string]::IsNullOrWhiteSpace($ProjectRoot)) {
    $ProjectRoot = Split-Path -Parent $PSScriptRoot
}

$expectedProjects = [ordered]@{
    ComHub_Core        = 'B804EDF09AAE4DA6'
    ComHub_Performance = 'AAE41D8E08DF6FFD'
    ComHub_Frontline   = 'F89FB9DC72B83EBB'
}
$vanillaGuid = '58D0FB3206B6F859'
$errors = [System.Collections.Generic.List[string]]::new()

foreach ($entry in $expectedProjects.GetEnumerator()) {
    $gprojPath = Join-Path $ProjectRoot "$($entry.Key)\$($entry.Key).gproj"
    if (-not (Test-Path -LiteralPath $gprojPath -PathType Leaf)) {
        $errors.Add("Missing project file: $gprojPath")
        continue
    }

    $text = Get-Content -LiteralPath $gprojPath -Raw
    if ($text -notmatch [regex]::Escape("ID `"$($entry.Key)`"")) {
        $errors.Add("Wrong or missing ID in $gprojPath")
    }
    if ($text -notmatch [regex]::Escape("GUID `"$($entry.Value)`"")) {
        $errors.Add("Wrong or missing GUID in $gprojPath")
    }
    if ($text -notmatch [regex]::Escape("`"$vanillaGuid`"")) {
        $errors.Add("Missing vanilla dependency in $gprojPath")
    }

    $balance = 0
    foreach ($character in $text.ToCharArray()) {
        if ($character -eq '{') { $balance++ }
        elseif ($character -eq '}') { $balance-- }
        if ($balance -lt 0) { break }
    }
    if ($balance -ne 0) {
        $errors.Add("Unbalanced braces in $gprojPath")
    }
}

$jsonFiles = Get-ChildItem -LiteralPath (Join-Path $ProjectRoot 'config') -Recurse -File -Filter '*.json'
foreach ($jsonFile in $jsonFiles) {
    try {
        $null = Get-Content -LiteralPath $jsonFile.FullName -Raw | ConvertFrom-Json
    }
    catch {
        $errors.Add("Invalid JSON: $($jsonFile.FullName): $($_.Exception.Message)")
    }
}

$scriptFiles = foreach ($projectName in $expectedProjects.Keys) {
    $scriptRoot = Join-Path $ProjectRoot "$projectName\Scripts"
    if (Test-Path -LiteralPath $scriptRoot -PathType Container) {
        Get-ChildItem -LiteralPath $scriptRoot -Recurse -File -Filter '*.c'
    }
}
foreach ($scriptFile in $scriptFiles) {
    $text = Get-Content -LiteralPath $scriptFile.FullName -Raw
    if ($text -notmatch '\b(CH_|ComHub_)') {
        $errors.Add("Unprefixed script file: $($scriptFile.FullName)")
    }

    $braceBalance = 0
    foreach ($character in $text.ToCharArray()) {
        if ($character -eq '{') { $braceBalance++ }
        elseif ($character -eq '}') { $braceBalance-- }
        if ($braceBalance -lt 0) { break }
    }
    if ($braceBalance -ne 0) {
        $errors.Add("Unbalanced braces in script: $($scriptFile.FullName)")
    }
}

$frontlineScripts = Get-ChildItem -LiteralPath (Join-Path $ProjectRoot 'ComHub_Frontline\Scripts') -Recurse -File -Filter '*.c'
foreach ($scriptFile in $frontlineScripts) {
    $text = Get-Content -LiteralPath $scriptFile.FullName -Raw
    if ($text -match '\bSCR_Campaign\w*' -or $text -match '\bCH_Conflict\w*') {
        $errors.Add("Conflict dependency is forbidden in standalone Frontline source: $($scriptFile.FullName)")
    }
}

$frontlineConfig = Get-Content -LiteralPath (Join-Path $ProjectRoot 'config\vertical-slice.json') -Raw | ConvertFrom-Json
$serverConfigPath = Join-Path $ProjectRoot 'deploy\server.json'
$hasServerConfig = Test-Path -LiteralPath $serverConfigPath -PathType Leaf
if ($hasServerConfig) {
    $serverConfig = Get-Content -LiteralPath $serverConfigPath -Raw | ConvertFrom-Json
} else {
    Write-Host 'No private deployment config. Skipping the server name and slot checks.'
}
$missionHeaderText = Get-Content -LiteralPath (Join-Path $ProjectRoot 'ComHub_Frontline\Missions\CH_Frontline_Test.conf') -Raw
$frontlineProjectText = Get-Content -LiteralPath (Join-Path $ProjectRoot 'ComHub_Frontline\ComHub_Frontline.gproj') -Raw
$factionManagerText = Get-Content -LiteralPath (Join-Path $ProjectRoot 'ComHub_Frontline\Prefabs\MP\Managers\Factions\CH_FactionManager_USxUSSRxFIA.et') -Raw
$coeTexturePath = Join-Path $ProjectRoot 'ComHub_Frontline\UI\Textures\Factions\COE_Oil_Logo_UI.edds'
$coeTextureMetaPath = "$coeTexturePath.meta"
$workshopThumbnailPath = Join-Path $ProjectRoot 'ComHub_Frontline\thumbnail.png'
$releaseNotePath = Join-Path $ProjectRoot 'frontline-1.4.1-change-note.txt'
if ($hasServerConfig -and $serverConfig.game.maxPlayers -ne 128) { $errors.Add('Dedicated server must expose the verified Reforger maximum of 128 player slots.') }
if ($missionHeaderText -notmatch '\bm_iPlayerCount\s+128\b') { $errors.Add('Mission header must advertise 128 players.') }
if ($missionHeaderText -notmatch 'm_sName\s+"Attack on Chevron of Everon Oil Corporation"') { $errors.Add('Mission header must expose the COE game-mode name.') }
if ([regex]::Match($missionHeaderText, 'm_sName\s+"([^"]+)"').Groups[1].Value.Length -gt 50) { $errors.Add('Mission header scenario name must not exceed the Workshop 50-character limit.') }
if ($frontlineProjectText -notmatch 'TITLE\s+"Attack on Chevron of Everon"') { $errors.Add('Workshop project title must use the publish-safe COE title.') }
if ($hasServerConfig -and $serverConfig.game.name -ne 'Attack on Chevron of Everon Oil Corporation | 128P Test') { $errors.Add('Dedicated-server browser name must expose the COE game-mode name.') }
if (-not (Test-Path -LiteralPath $coeTexturePath -PathType Leaf) -or -not (Test-Path -LiteralPath $coeTextureMetaPath -PathType Leaf)) { $errors.Add('COE faction logo is missing its imported EDDS texture or metadata.') }
if (-not (Test-Path -LiteralPath $workshopThumbnailPath -PathType Leaf)) { $errors.Add('COE Workshop thumbnail is missing.') }
if (-not (Test-Path -LiteralPath $releaseNotePath -PathType Leaf)) { $errors.Add('Frontline 1.4.1 release note is missing.') }
elseif ((Get-Content -LiteralPath $releaseNotePath -Raw) -notmatch '^Frontline 1\.4\.1\b') { $errors.Add('Release note must identify Frontline 1.4.1.') }
if ($factionManagerText -notmatch 'Name\s+"COE"' -or $factionManagerText -notmatch 'Icon\s+"\{3F1A9162113F3736\}UI/Textures/Factions/COE_Oil_Logo_UI\.edds"' -or $factionManagerText -notmatch 'm_sFactionFlag\s+"\{3F1A9162113F3736\}UI/Textures/Factions/COE_Oil_Logo_UI\.edds"') { $errors.Add('COE faction UI must use the custom COE Oil badge.') }
if ($factionManagerText -notmatch '"\{8053DB656DD18B14\}Configs/Factions/FIA\.conf"') { $errors.Add('COE rebrand must retain the vanilla FIA faction config for compatibility.') }
$factionLimitMatches = [regex]::Matches($missionHeaderText, 'm_sFactionKey\s+"(US|USSR|FIA)"\s+m_iFactionLimit\s+(\d+)', [System.Text.RegularExpressions.RegexOptions]::Singleline)
$factionLimits = @{}
foreach ($match in $factionLimitMatches) { $factionLimits[$match.Groups[1].Value] = [int]$match.Groups[2].Value }
if ($factionLimits['US'] -ne 58 -or $factionLimits['USSR'] -ne 58 -or $factionLimits['FIA'] -ne 12) { $errors.Add('Faction limits must be US 58, USSR 58, and FIA 12.') }
if (($factionLimits.Values | Measure-Object -Sum).Sum -ne 128) { $errors.Add('Faction limits must sum to the 128-player mission capacity.') }
if ($frontlineConfig.playerCapacity.total -ne 128 -or $frontlineConfig.playerCapacity.BLUFOR -ne 58 -or $frontlineConfig.playerCapacity.REDFOR -ne 58 -or $frontlineConfig.playerCapacity.FIA -ne 12) {
    $errors.Add('Vertical-slice player-capacity contract must match 58 US, 58 USSR, and 12 FIA.')
}
$baseById = @{}
foreach ($base in $frontlineConfig.bases) { $baseById[$base.id] = $base }
if (@($frontlineConfig.bases | Where-Object initialOwner -eq 'BLUFOR').Count -ne 1) { $errors.Add('Vertical slice must begin with exactly one BLUFOR base.') }
if (@($frontlineConfig.bases | Where-Object initialOwner -eq 'REDFOR').Count -ne 1) { $errors.Add('Vertical slice must begin with exactly one REDFOR base.') }
if (@($frontlineConfig.bases | Where-Object initialOwner -eq 'FIA').Count -ne 10) { $errors.Add('Highway test must begin with exactly ten FIA objectives.') }
if ($frontlineConfig.bases.Count -ne 12) { $errors.Add('Highway test must define exactly twelve strategic objectives.') }
if ($frontlineConfig.captureSeconds -ne 333) { $errors.Add('Capture duration policy must be 333 seconds.') }
foreach ($base in $frontlineConfig.bases) {
    foreach ($neighborId in $base.neighbors) {
        if (-not $baseById.ContainsKey($neighborId)) {
            $errors.Add("Unknown neighbor $neighborId on base $($base.id).")
            continue
        }
        if ($baseById[$neighborId].neighbors -notcontains $base.id) {
            $errors.Add("Non-reciprocal edge $($base.id) -> $neighborId.")
        }
    }
}

$configuredBaseIds = @($frontlineConfig.bases.id)
$layerText = Get-Content -LiteralPath (Join-Path $ProjectRoot 'ComHub_Frontline\Worlds\CommunityHub\CH_Frontline_Test_Layers\default.layer') -Raw
$layerBaseIds = @([regex]::Matches($layerText, 'm_sBaseId "([^"]+)"') | ForEach-Object { $_.Groups[1].Value })
$deploymentSpawnCount = [regex]::Matches($layerText, '\bm_bShowInDeployMapOnly\s+1\b').Count
if ($deploymentSpawnCount -ne 3) { $errors.Add("All three faction spawn points must be visible in the deployment map; found $deploymentSpawnCount enabled spawns.") }
$runtimeText = Get-Content -LiteralPath (Join-Path $ProjectRoot 'ComHub_Frontline\Scripts\Game\CommunityHub\Frontline\CH_FrontlineRuntimeBootstrap.c') -Raw
$logisticsModelsText = Get-Content -LiteralPath (Join-Path $ProjectRoot 'ComHub_Frontline\Scripts\Game\CommunityHub\Frontline\CH_LogisticsModels.c') -Raw
$gameModeComponentText = Get-Content -LiteralPath (Join-Path $ProjectRoot 'ComHub_Frontline\Scripts\Game\CommunityHub\Frontline\CH_FrontlineGameModeComponent.c') -Raw
$buildInfoText = Get-Content -LiteralPath (Join-Path $ProjectRoot 'ComHub_Core\Scripts\Game\CommunityHub\Core\CH_BuildInfo.c') -Raw
if ($buildInfoText -notmatch 'VERSION\s*=\s*"1\.4\.1-server-test"' -or $buildInfoText -notmatch 'SCHEMA_VERSION\s*=\s*2') {
    $errors.Add('Build identity must be 1.4.1-server-test with unchanged schema 2.')
}
if ($runtimeText -notmatch 'CAPTURE_DURATION_SECONDS\s*=\s*333\.0') { $errors.Add('Runtime capture duration must remain synchronized at 333 seconds.') }
$runtimeBaseIds = @([regex]::Matches($runtimeText, 'CreateBase\("([^"]+)"') | ForEach-Object { $_.Groups[1].Value })
foreach ($baseId in $configuredBaseIds) {
    if ($layerBaseIds -notcontains $baseId) { $errors.Add("Configured base $baseId has no authored sector layer binding.") }
    if ($runtimeBaseIds -notcontains $baseId) { $errors.Add("Configured base $baseId has no runtime registry definition.") }
}
foreach ($baseId in $layerBaseIds) {
    if ($configuredBaseIds -notcontains $baseId) { $errors.Add("Layer sector $baseId is missing from vertical-slice.json.") }
}
if (($layerBaseIds | Select-Object -Unique).Count -ne $layerBaseIds.Count) { $errors.Add('Authored sector layer contains duplicate base IDs.') }
if (($runtimeBaseIds | Select-Object -Unique).Count -ne $runtimeBaseIds.Count) { $errors.Add('Runtime registry contains duplicate base IDs.') }

$highwayControl = $baseById['FIA_BASE_02']
if (-not $highwayControl -or $highwayControl.name -notmatch 'Morton' -or $highwayControl.worldBinding.position[0] -ne 6800 -or $highwayControl.worldBinding.position[2] -ne 4700) {
    $errors.Add('Highway Control must remain at the established Morton junction, grid 068 047.')
}

$assetPolicy = Get-Content -LiteralPath (Join-Path $ProjectRoot 'config\asset-policy.json') -Raw | ConvertFrom-Json
if ($assetPolicy.rankAffectsAssetAccess -ne $false) { $errors.Add('Player rank must not affect frontline asset access.') }
$logisticsPolicy = Get-Content -LiteralPath (Join-Path $ProjectRoot 'config\logistics.json') -Raw | ConvertFrom-Json
$expectedRelayBaseIds = @('BLUFOR_HQ', 'REDFOR_HQ', 'FIA_BASE_02', 'FIA_BASE_03', 'FIA_MAIN_ROUTE_01', 'FIA_BASE_04', 'FIA_EAST_02')
$configuredRelayBaseIds = @($logisticsPolicy.radioRelay.approvedBaseIds)
if ($logisticsPolicy.radioRelay.approvedSiteCount -ne 7 -or $configuredRelayBaseIds.Count -ne 7) {
    $errors.Add('Radio system must define exactly seven approved relay sites.')
}
if (@($configuredRelayBaseIds | Sort-Object -Unique).Count -ne 7) {
    $errors.Add('Approved radio-relay base IDs must be unique.')
}
foreach ($relayBaseId in $expectedRelayBaseIds) {
    if ($configuredRelayBaseIds -notcontains $relayBaseId) { $errors.Add("Required radio-relay site $relayBaseId is missing.") }
    if (-not $baseById.ContainsKey($relayBaseId)) { $errors.Add("Radio-relay site $relayBaseId has no strategic-base definition.") }
}
foreach ($relayBaseId in $configuredRelayBaseIds) {
    if ($expectedRelayBaseIds -notcontains $relayBaseId) { $errors.Add("Unexpected radio-relay site $relayBaseId is configured.") }
}
if ($logisticsPolicy.radioRelay.coverageRadiusMeters -ne 7500) { $errors.Add('Each approved radio relay must use the validated 7,500-metre coverage radius.') }
if ($logisticsPolicy.radioRelay.upkeepOilPerHour -ne 1 -or $logisticsPolicy.radioRelay.upkeepIntervalMinutes -ne 60) { $errors.Add('An online radio relay must consume exactly one oil barrel every 60 minutes.') }
if ($logisticsPolicy.radioRelay.offlineWhenUnpaid -ne $true -or $logisticsPolicy.radioRelay.disabledOnCaptureUntilRefueled -ne $true) { $errors.Add('Relays must go offline without upkeep and after capture until refueled.') }
if ($logisticsPolicy.facilities.radioRelay.supplyCost -ne 300 -or $logisticsPolicy.facilities.radioRelay.firstHourRequiresOil -ne $true) { $errors.Add('Building a radio relay must cost 300 supplies and immediately require its first oil barrel.') }

$relayPositions = @()
foreach ($relayBaseId in $configuredRelayBaseIds) {
    $relayBase = $baseById[$relayBaseId]
    if ($relayBase -and $relayBase.worldBinding.position.Count -ge 3) {
        $relayPositions += ,@([double]$relayBase.worldBinding.position[0], [double]$relayBase.worldBinding.position[2])
    }
}
$coverageSampleCount = 0
$coverageCoveredCount = 0
$coverageRadiusSquared = [double]$logisticsPolicy.radioRelay.coverageRadiusMeters * [double]$logisticsPolicy.radioRelay.coverageRadiusMeters
for ($sampleX = 500; $sampleX -le 12750; $sampleX += 250) {
    for ($sampleZ = 500; $sampleZ -le 12750; $sampleZ += 250) {
        $coverageSampleCount++
        $sampleCovered = $false
        foreach ($relayPosition in $relayPositions) {
            $deltaX = $sampleX - $relayPosition[0]
            $deltaZ = $sampleZ - $relayPosition[1]
            if (($deltaX * $deltaX) + ($deltaZ * $deltaZ) -le $coverageRadiusSquared) {
                $sampleCovered = $true
                break
            }
        }
        if ($sampleCovered) { $coverageCoveredCount++ }
    }
}
if ($coverageSampleCount -eq 0) {
    $errors.Add('Radio-relay coverage validator produced no samples.')
}
else {
    $calculatedCoveragePercent = 100.0 * $coverageCoveredCount / $coverageSampleCount
    if ($calculatedCoveragePercent -lt 99) {
        $errors.Add("Seven-relay coverage is only $([math]::Round($calculatedCoveragePercent, 2)) percent; at least 99 percent is required.")
    }
    if ([math]::Abs($calculatedCoveragePercent - [double]$logisticsPolicy.radioRelay.coverageValidation.calculatedPercent) -gt 0.01) {
        $errors.Add('Recorded radio-relay coverage percentage does not match the independently calculated result.')
    }
}
if ($logisticsPolicy.vehicleOilCosts.PSObject.Properties.Name -contains 'lightTransport' -or $logisticsPolicy.vehicleOilCosts.PSObject.Properties.Name -contains 'supplyTruck') {
    $errors.Add('Unarmed light transport and supply trucks must not consume oil.')
}
if ($logisticsPolicy.supply.conventionalHomeHq.productionPerMinute -lt 500) { $errors.Add('Conventional HQ output must sustain at least five 100-supply test truckloads per minute.') }
if ($logisticsPolicy.supply.fiaAirportMain.productionPerMinute -lt 450) { $errors.Add('FIA Airport Command must produce at least 450 supplies per minute for the scaled test.') }
if ($logisticsPolicy.vehicleCargo.transferBatch -ne 100 -or $logisticsPolicy.vehicleCargo.interactionRadiusMeters -ne 15) { $errors.Add('Vehicle logistics must transfer 100 supplies per action within 15 metres.') }
if ($logisticsPolicy.vehicleCargo.fallbackAppliesToEveryBaseVehicle -ne $true) { $errors.Add('Every base vehicle must receive a fallback supply-cargo capacity.') }
if ($logisticsPolicy.vehicleCargo.capacities.supplyTruck -lt 1000 -or $logisticsPolicy.vehicleCargo.capacities.lightVehicle -lt 200) { $errors.Add('Supply trucks must carry at least 1000 supplies and light vehicles at least 200.') }
if ($logisticsPolicy.vehicleCargo.authority -ne 'server' -or $logisticsPolicy.vehicleCargo.sourceDebitAndDestinationCreditAreAtomic -ne $true) { $errors.Add('Vehicle supply movement must remain server-authoritative and atomic.') }
$oilVehicleCargo = $logisticsPolicy.oil.vehicleCargo
if ($oilVehicleCargo.capacityBarrels -ne 16 -or $oilVehicleCargo.transferBatchBarrels -ne 1 -or $oilVehicleCargo.interactionRadiusMeters -ne 15) { $errors.Add('Oil trucks must carry 16 barrels and transfer one visible barrel per action within 15 metres.') }
if ($oilVehicleCargo.oneVisibleBarrelPerUnit -ne $true -or $oilVehicleCargo.authority -ne 'server' -or $oilVehicleCargo.sourceDebitAndDestinationCreditAreAtomic -ne $true) { $errors.Add('Oil-truck cargo must remain visible, server-authoritative, and atomic.') }
if ($oilVehicleCargo.pickupRequiresProducerOrOilStorage -ne $true -or $oilVehicleCargo.unloadRequiresOilStorage -ne $true -or $oilVehicleCargo.destroyedVehicleCargoIsLost -ne $true) { $errors.Add('Oil-truck source, destination, and destroyed-cargo rules are incomplete.') }
foreach ($requiredOilTruck in @('M923A1_transport', 'Ural4320_transport', 'Ural4320_FIA_transport')) {
    if ($oilVehicleCargo.supportedVehicles -notcontains $requiredOilTruck) { $errors.Add("Oil cargo is missing supported truck $requiredOilTruck.") }
}
if ($logisticsPolicy.vehicleRequest.authority -ne 'server' -or $logisticsPolicy.vehicleRequest.requestedVehiclesSpawnEmpty -ne $true -or $logisticsPolicy.vehicleRequest.cargoFillChargedAtActualTransferredAmount -ne $true) { $errors.Add('Request-tent vehicles must spawn empty and charge cargo only when it is actually loaded.') }
if ($logisticsPolicy.vehicleRequest.blockedPadPreventsCharge -ne $true -or $logisticsPolicy.vehicleRequest.spawnPadClearRadiusMeters -lt 6) { $errors.Add('A blocked request pad must prevent the vehicle charge and spawn.') }
foreach ($factionKey in @('BLUFOR', 'REDFOR', 'FIA')) {
    $vehiclePrefabs = $logisticsPolicy.vehicleRequest.factionPrefabs.$factionKey
    if (-not $vehiclePrefabs.lightTransport -or -not $vehiclePrefabs.supplyTruck -or -not $vehiclePrefabs.apc) { $errors.Add("$factionKey must have faction-correct light-transport, supply-truck, and APC request prefabs.") }
    foreach ($vehiclePrefab in @($vehiclePrefabs.lightTransport, $vehiclePrefabs.supplyTruck, $vehiclePrefabs.apc)) {
        if ($vehiclePrefab -notmatch '^\{[0-9A-F]{16}\}Prefabs/Vehicles/.+\.et$') {
            $errors.Add("$factionKey vehicle requests must use exact GUID-qualified prefab resources; invalid value: $vehiclePrefab")
        }
    }
}
$terminalPrefabs = @(
    'ComHub_Frontline\Prefabs\CommunityHub\Logistics\CH_RequestTerminal.et',
    'ComHub_Frontline\Prefabs\CommunityHub\Logistics\CH_RequestTerminal_USSR.et',
    'ComHub_Frontline\Prefabs\CommunityHub\Logistics\CH_RequestTerminal_FIA.et'
)
foreach ($terminalPrefabPath in $terminalPrefabs) {
    $terminalPrefabText = Get-Content -LiteralPath (Join-Path $ProjectRoot $terminalPrefabPath) -Raw
    if ($terminalPrefabText -notmatch 'CH_RequestLightTransportUserAction' -or $terminalPrefabText -notmatch 'CH_RequestSupplyTruckUserAction' -or $terminalPrefabText -notmatch 'CH_RequestArmoredVehicleUserAction') {
        $errors.Add("Request terminal $terminalPrefabPath is missing vehicle pull actions.")
    }
    if ($terminalPrefabText -match 'CH_RequestTankUserAction') {
        $errors.Add("Request terminal $terminalPrefabPath must not expose the deferred tank action.")
    }
    foreach ($requiredAction in @('CH_BuildRadioRelayUserAction', 'CH_ServiceRadioRelayUserAction', 'CH_ShowBaseEconomyStatusUserAction', 'CH_LoadVehicleOilUserAction', 'CH_UnloadVehicleOilUserAction')) {
        if ($terminalPrefabText -notmatch [regex]::Escape($requiredAction)) {
            $errors.Add("Request terminal $terminalPrefabPath is missing required action $requiredAction.")
        }
    }
    foreach ($forbiddenTentSupplyAction in @('CH_LoadVehicleSuppliesUserAction', 'CH_UnloadVehicleSuppliesUserAction')) {
        if ($terminalPrefabText -match [regex]::Escape($forbiddenTentSupplyAction)) {
            $errors.Add("Request terminal $terminalPrefabPath must not expose supply-storage action $forbiddenTentSupplyAction.")
        }
    }
}
$workshopPrefabs = [ordered]@{
    'ComHub_Frontline\Prefabs\CommunityHub\Logistics\CH_VehicleWorkshop_US.et'   = 'VehicleMaintenance_S_US_01.et'
    'ComHub_Frontline\Prefabs\CommunityHub\Logistics\CH_VehicleWorkshop_USSR.et' = 'VehicleMaintenance_S_USSR_01.et'
    'ComHub_Frontline\Prefabs\CommunityHub\Logistics\CH_VehicleWorkshop_FIA.et'  = 'VehicleMaintenance_S_FIA_01.et'
}
foreach ($workshopEntry in $workshopPrefabs.GetEnumerator()) {
    $workshopPath = Join-Path $ProjectRoot $workshopEntry.Key
    if (-not (Test-Path -LiteralPath $workshopPath -PathType Leaf)) {
        $errors.Add("Missing standalone vehicle workshop: $($workshopEntry.Key)")
        continue
    }
    $workshopText = Get-Content -LiteralPath $workshopPath -Raw
    foreach ($requiredWorkshopToken in @($workshopEntry.Value, 'CH_LogisticsTerminalComponent', 'CH_RequestLightTransportUserAction', 'CH_RequestSupplyTruckUserAction', 'CH_RequestArmoredVehicleUserAction')) {
        if ($workshopText -notmatch [regex]::Escape($requiredWorkshopToken)) {
            $errors.Add("Vehicle workshop $($workshopEntry.Key) is missing required token $requiredWorkshopToken.")
        }
    }
    if ($workshopText -match 'CH_RequestTankUserAction') {
        $errors.Add("Vehicle workshop $($workshopEntry.Key) must not expose the deferred tank action.")
    }
}
foreach ($workshopRuntimeToken in @('CH_VehicleWorkshop_US.et', 'CH_VehicleWorkshop_USSR.et', 'CH_VehicleWorkshop_FIA.et', 'facilityTerminal.Configure(baseId)')) {
    if ($runtimeText -notmatch [regex]::Escape($workshopRuntimeToken)) { $errors.Add("Standalone repair-workshop integration is missing required token $workshopRuntimeToken.") }
}
if ($runtimeText -notmatch 'vehicle_spawn_pad_blocked_move_existing_vehicle' -or $runtimeText -notmatch 'vehicle_spawn_failed_refunded') { $errors.Add('Vehicle requests must reject a blocked pad and refund a failed spawn.') }
foreach ($armorRuntimeToken in @('VEHICLE_US_APC', 'VEHICLE_USSR_APC', 'VEHICLE_FIA_APC', 'CountActiveArmor', 'active_armor_cap_reached', 'requires_oil_storage', 'CH_EAssetCurrency.OIL')) {
    if ($runtimeText -notmatch [regex]::Escape($armorRuntimeToken)) { $errors.Add("Armored-vehicle request integration is missing required token $armorRuntimeToken.") }
}
foreach ($oilCargoRuntimeToken in @('CH_VehicleOilCargoRecord', 'CAPACITY_BARRELS = 16', 'TryLoadVehicleOil', 'TryUnloadVehicleOil', 'SpawnVehicleOilVisual', 'PruneDestroyedVehicleOilCargo', 'vehicle_barrel_loaded', 'vehicle_barrel_unloaded', 'destroyed_vehicle_oil_lost')) {
    if ($runtimeText -notmatch [regex]::Escape($oilCargoRuntimeToken) -and $logisticsModelsText -notmatch [regex]::Escape($oilCargoRuntimeToken)) { $errors.Add("Oil-truck runtime is missing required token $oilCargoRuntimeToken.") }
}
$oilCargoVisualPath = Join-Path $ProjectRoot 'ComHub_Frontline\Prefabs\CommunityHub\Logistics\CH_OilCargoBarrelVisual.et'
if (-not (Test-Path -LiteralPath $oilCargoVisualPath -PathType Leaf)) {
    $errors.Add('Missing render-only oil-cargo barrel prefab.')
}
else {
    $oilCargoVisualText = Get-Content -LiteralPath $oilCargoVisualPath -Raw
    if ($oilCargoVisualText -notmatch '^ScriptModel\s*\{' -or $oilCargoVisualText -notmatch '\bType\s+2\b' -or $oilCargoVisualText -notmatch 'BarrelMetal_01\.xob') {
        $errors.Add('Oil-cargo barrel prefab must remain a single ScriptModel with physics set to None (Type 2).')
    }
    if ($oilCargoVisualText -notmatch '\bRplComponent\s+"\{[0-9A-F]{16}\}"\s*\{') {
        $errors.Add('Oil-cargo barrel prefab needs a replication component so server-spawned visuals reach clients.')
    }
    if ($oilCargoVisualText -notmatch '\bCH_OilCargoVisualComponent\s+"\{[0-9A-F]{16}\}"\s*\{') {
        $errors.Add('Oil-cargo barrel prefab needs the explicit multiplayer truck-attachment component.')
    }
    if ([regex]::Matches($oilCargoVisualText, '\b[A-Za-z0-9_]+Component\s+"\{[0-9A-F]{16}\}"\s*\{').Count -ne 2 -or $oilCargoVisualText -match '\bchildren\s*\{') {
        $errors.Add('Oil-cargo barrel prefab may contain only replication and truck-attachment components, with no child entities.')
    }
}
if ($runtimeText -notmatch 'SpawnVehicleOilVisual[\s\S]*?Resource\.Load\(VEHICLE_OIL_VISUAL\)') {
    $errors.Add('Vehicle oil visuals must load the render-only cargo prefab, not the physical oil-storage composition.')
}
if ($runtimeText -notmatch 'ClearFlags\(EntityFlags\.TRACEABLE\)') {
    $errors.Add('Vehicle oil visuals must be non-traceable as well as physics-free.')
}
$oilCargoAttachmentText = Get-Content -LiteralPath (Join-Path $ProjectRoot 'ComHub_Frontline\Scripts\Game\CommunityHub\Frontline\CH_OilCargoVisualComponent.c') -Raw
foreach ($attachmentToken in @('[RplProp(onRplName: "OnAttachmentStateReplicated")]', 'ConfigureAttachment', 'Replication.FindItem(m_ParentRplId)', 'barrelRpl.GetNode().SetParent(parentRpl.GetNode())', 'parent.AddChild(barrel, -1)', 'barrel.SetLocalTransform(localTransform)', 'ATTACH_RETRY_LIMIT = 50', 'ClearFlags(EntityFlags.TRACEABLE)')) {
    if ($oilCargoAttachmentText -notmatch [regex]::Escape($attachmentToken)) { $errors.Add("Multiplayer oil-barrel attachment is missing required token $attachmentToken.") }
}
if ($runtimeText -notmatch 'attachment\.ConfigureAttachment\(cargo\.m_pVehicle, localOffset\)' -or $runtimeText -notmatch 'vehicle_barrel_attachment_failed') {
    $errors.Add('Vehicle oil visual spawning must configure the replicated parent attachment and fail atomically if that setup fails.')
}
if ($runtimeText -notmatch 'SpawnOilProductionMarker[\s\S]*?Resource\.Load\(OIL_STORAGE\)') {
    $errors.Add('Stationary oil-production markers must retain the full oil-storage composition.')
}
if ($logisticsPolicy.vehicleRequest.tankIntegration.runtimeHookReady -ne $true -or $logisticsPolicy.vehicleRequest.tankIntegration.visibleActionEnabled -ne $false) {
    $errors.Add('Tank integration must retain its runtime hook while keeping the visible request action disabled until clean licensed assets pass validation.')
}
foreach ($captureHudToken in @('BroadcastCaptureState', 'CONTESTED - CLEAR ENEMY PRESENCE', 'ROUTE LOCKED - CAPTURE CONNECTED OBJECTIVE FIRST', 'ChangeProgressBarFinish', 'CAPTURE_DURATION_MS = 333000')) {
    if ($gameModeComponentText -notmatch [regex]::Escape($captureHudToken)) { $errors.Add("Capture HUD is missing required token $captureHudToken.") }
}
foreach ($starterLogisticsToken in @('SupplyCache_S_US_01.et', 'SupplyCache_S_USSR_01.et', 'SupplyCache_S_FIA_01.et', 'SpawnSupplyStorage', 'FindSupplyResourceComponent', 'RegisterNativeStorage')) {
    if ($runtimeText -notmatch [regex]::Escape($starterLogisticsToken)) { $errors.Add("Default base logistics is missing required token $starterLogisticsToken.") }
}
foreach ($captureOwnershipToken in @('native_supply_storage', 'ApplyBaseOwnershipToRegisteredObjects', 'ApplyFactionToEntityHierarchyInternal', 'captured_base_services_reaffiliated', 'follows_base_owner=', 'supplies_preserved=true')) {
    if ($runtimeText -notmatch [regex]::Escape($captureOwnershipToken)) { $errors.Add("Captured-base service ownership is missing required token $captureOwnershipToken.") }
}
if ($runtimeText -notmatch 'RegisterBaseEconomyObject\(vehicle,[\s\S]*?, false\)') {
    $errors.Add('Requested vehicles must opt out of following later strategic-base ownership changes.')
}
foreach ($ownershipRecordToken in @('m_pEntity', 'm_bFollowsBaseOwnership')) {
    if ($logisticsModelsText -notmatch [regex]::Escape($ownershipRecordToken)) { $errors.Add("Base economy ownership record is missing $ownershipRecordToken.") }
}
$supplyTransactionText = Get-Content -LiteralPath (Join-Path $ProjectRoot 'ComHub_Frontline\Scripts\Game\CommunityHub\Frontline\CH_SupplyTransactions.c') -Raw
foreach ($nativeSupplyToken in @('native_storage_registered', 'vanilla_resource_container', 'GetResourceValue', 'SetResourceValue', 'TryGetBalance')) {
    if ($supplyTransactionText -notmatch [regex]::Escape($nativeSupplyToken)) { $errors.Add("Native supply-storage transactions are missing required token $nativeSupplyToken.") }
}
$loadoutManagerText = Get-Content -LiteralPath (Join-Path $ProjectRoot 'ComHub_Frontline\Prefabs\MP\Managers\Loadouts\CH_LoadoutManager_USxUSSRxFIA.et') -Raw
$fiaRandomLoadoutText = Get-Content -LiteralPath (Join-Path $ProjectRoot 'ComHub_Frontline\Scripts\Game\CommunityHub\Frontline\CH_RandomFiaPlayerLoadout.c') -Raw
foreach ($campaignPlayerToken in @('CH_RandomFiaPlayerLoadout', 'Campaign_US_Player_Rifleman.et', 'Campaign_USSR_Player_Rifleman.et', 'Campaign_FIA_Player.et')) {
    if ($loadoutManagerText -notmatch [regex]::Escape($campaignPlayerToken)) { $errors.Add("Player loadout manager is missing campaign-ready prefab token $campaignPlayerToken.") }
}
foreach ($fiaExplosiveToken in @('Character_FIA_Sapper.et', 'm_fSapperChance', '0.35')) {
    if ($fiaRandomLoadoutText -notmatch [regex]::Escape($fiaExplosiveToken)) { $errors.Add("Random FIA explosive loadout is missing required token $fiaExplosiveToken.") }
}
$mapMarkerUtilityText = Get-Content -LiteralPath (Join-Path $ProjectRoot 'ComHub_Frontline\Scripts\Game\CommunityHub\Frontline\CH_MapMarkerUtilities.c') -Raw
foreach ($playerMarkerToken in @('SetCustomText("YOU")', 'SetRotation(Math.Round(playerEntity.GetAngles()[1]))', 'OnCreateMarker(true)', 'self_marker_widget_ready', 'CH_MapMarkerUtilities.ResolvePlacedIcon')) {
    if ($gameModeComponentText -notmatch [regex]::Escape($playerMarkerToken)) { $errors.Add("The local player map marker is missing required lifecycle token $playerMarkerToken.") }
}
foreach ($markerValidationToken in @('GetMarkerEntryConfigByType', 'GetIconEntry', 'CIRCLE', 'DOT', 'imageSet.IsEmpty', 'imageQuad.IsEmpty')) {
    if ($mapMarkerUtilityText -notmatch [regex]::Escape($markerValidationToken)) { $errors.Add("Map-marker icon validation is missing required token $markerValidationToken.") }
}
foreach ($taskToken in @('SCR_TaskSystem.GetInstance', 'CreateTask(FRONTLINE_TASK', 'SCR_ETaskVisibility.EVERYONE', 'SCR_ETaskUIVisibility.ALL', 'objective_tasks_ready')) {
    if ($runtimeText -notmatch [regex]::Escape($taskToken)) { $errors.Add("Task System integration is missing required token $taskToken.") }
}
foreach ($currentObjectiveToken in @('GetCurrentAttackObjective', 'GetUrgentDefendObjective', 'GetCaptureProgressPercent', '"ATK"', '"DEF"', 'FIA_STOP_US', 'FIA_STOP_USSR', 'AddMarkerFactionFlags', 'OBJECTIVE_MARKER2')) {
	if ($runtimeText -notmatch [regex]::Escape($currentObjectiveToken)) { $errors.Add("Moving current-objective integration is missing required token $currentObjectiveToken.") }
}
$compassScriptPath = Join-Path $ProjectRoot 'ComHub_Frontline\Scripts\Game\CommunityHub\Frontline\CH_TacticalCompassHud.c'
$compassLayoutPath = Join-Path $ProjectRoot 'ComHub_Frontline\UI\layouts\Frontline\CH_TacticalCompass.layout'
if (-not (Test-Path -LiteralPath $compassScriptPath -PathType Leaf) -or -not (Test-Path -LiteralPath $compassLayoutPath -PathType Leaf)) {
    $errors.Add('Dependency-free tactical compass script or layout is missing.')
}
else {
    $compassText = Get-Content -LiteralPath $compassScriptPath -Raw
    foreach ($compassToken in @('GetCurrentCamera', 'Math3D.MatrixToAngles', 'Math.Repeat', 'SCR_StringHelper.PadLeft', 'IsAnyMenuOpen', 'mapEntity.IsOpen')) {
        if ($compassText -notmatch [regex]::Escape($compassToken)) { $errors.Add("Tactical compass is missing required token $compassToken.") }
    }
    if ($gameModeComponentText -notmatch 'CallLater\(UpdateTacticalCompass, 100, true\)' -or $gameModeComponentText -notmatch 'Remove\(UpdateTacticalCompass\)') {
        $errors.Add('Tactical compass must use a removable 100-ms client update loop.')
    }
}
if ($frontlineConfig.routeRules.currentObjectiveMarkers.visibility -ne 'faction') { $errors.Add('Moving attack and defend markers must be faction-visible.') }
if ($frontlineConfig.routeRules.currentObjectiveMarkers.defend -notmatch 'separately and simultaneously') { $errors.Add('An active defend marker must coexist with the faction attack marker.') }
if ($frontlineConfig.capturePopulationPolicy.testMinimumAttackers -ne 1 -or $frontlineConfig.capturePopulationPolicy.activeBuild -ne 'testMinimumAttackers') { $errors.Add('This solo-capable test build must require one attacker.') }
if ($frontlineConfig.capturePopulationPolicy.plannedLiveMinimumAttackers -ne 2 -or $frontlineConfig.capturePopulationPolicy.plannedLowPopulationException -notmatch '3 or fewer') { $errors.Add('The planned live capture policy must record two attackers with a low-population exception.') }
$relaySourceSiteCount = [regex]::Matches($runtimeText, '\.m_bAllowsRadioRelay\s*=\s*true\s*;').Count
if ($relaySourceSiteCount -ne 7) { $errors.Add("Runtime registry must enable exactly seven radio-relay sites; found $relaySourceSiteCount.") }
foreach ($relayRuntimeToken in @('ProcessRadioRelayUpkeep', 'FundRadioRelayForHour', 'coverage_validated', 'relay_offline')) {
    if ($runtimeText -notmatch [regex]::Escape($relayRuntimeToken)) { $errors.Add("Radio-relay runtime is missing required token $relayRuntimeToken.") }
}
if ($logisticsPolicy.baseEconomy.supplyAuthority -notmatch 'vanilla SCR_ResourceComponent' -or $logisticsPolicy.baseEconomy.requestTentHasSupplyInventory -ne $false -or $logisticsPolicy.baseEconomy.requestTentOnlySubmitsBuildAndVehicleRequests -ne $true) { $errors.Add('Vanilla supply storage must be authoritative and the request tent must not have a supply inventory.') }
if ($logisticsPolicy.oil.homeDelivery.intervalMinutes -ne 60 -or $logisticsPolicy.oil.homeDelivery.barrelsPerFaction -ne 32) { $errors.Add('All factions must receive a 32-barrel home oil delivery every 60 minutes.') }
$profileText = Get-Content -LiteralPath (Join-Path $ProjectRoot 'ComHub_Core\Scripts\Game\CommunityHub\Core\CH_ProfileContracts.c') -Raw
$logisticsModelText = Get-Content -LiteralPath (Join-Path $ProjectRoot 'ComHub_Frontline\Scripts\Game\CommunityHub\Frontline\CH_LogisticsModels.c') -Raw
$logisticsActionText = Get-Content -LiteralPath (Join-Path $ProjectRoot 'ComHub_Frontline\Scripts\Game\CommunityHub\Frontline\CH_LogisticsUserActions.c') -Raw
foreach ($profileToken in @('CURRENT_SCHEMA = 3', 'SCR_PlayerIdentityUtils.GetPlayerIdentityId', '$profile:CommunityHub/Profiles', 'RecordOilSale', 'MAX_CORRELATION_HISTORY = 256', 'lifetimeOilSold')) {
    if (($profileText + $runtimeText) -notmatch [regex]::Escape($profileToken)) { $errors.Add("Persistent oil-sale profile integration is missing required token $profileToken.") }
}
foreach ($provenanceToken in @('m_iBlockedFromSaleBarrels', 'm_mBlockedOilByBase', 'ConsumeBlockedBaseOil', 'AddBlockedBaseOil', 'InitializeHomeOilProvenance', 'vehicle_has_no_sale_eligible_oil')) {
    if (($logisticsModelText + $runtimeText) -notmatch [regex]::Escape($provenanceToken)) { $errors.Add("Oil provenance integration is missing required token $provenanceToken.") }
}
if ($logisticsModelText -notmatch 'SALE_CURRENCY_PER_BARREL\s*=\s*10' -or $logisticsActionText -notmatch 'class CH_SellVehicleOilUserAction') {
    $errors.Add('Home-FOB oil sale must award the fixed first-test price through its dedicated server action.')
}
$requestTerminalFiles = Get-ChildItem -LiteralPath (Join-Path $ProjectRoot 'ComHub_Frontline\Prefabs\CommunityHub\Logistics') -File -Filter 'CH_RequestTerminal*.et'
foreach ($terminalFile in $requestTerminalFiles) {
    $terminalText = Get-Content -LiteralPath $terminalFile.FullName -Raw
    if ($terminalText -notmatch 'CH_SellVehicleOilUserAction' -or $terminalText -notmatch 'Sell 1 Transported Oil Barrel at Home FOB \(10 credits\)') {
        $errors.Add("Oil sale action is missing from logistics terminal $($terminalFile.Name).")
    }
}
if ($logisticsPolicy.vehicleCaps.BLUFOR.armor -ne 2 -or $logisticsPolicy.vehicleCaps.REDFOR.armor -ne 2 -or $logisticsPolicy.vehicleCaps.FIA.armor -ne 1) { $errors.Add('Armor caps must be BLUFOR 2, REDFOR 2, and FIA 1.') }
if ($logisticsPolicy.playerOrganization.groups.BLUFOR -ne 58 -or $logisticsPolicy.playerOrganization.groups.REDFOR -ne 58 -or $logisticsPolicy.playerOrganization.groups.FIA -ne 12) { $errors.Add('Temporary faction megagroups must match faction slot limits.') }
$fiaAirport = $baseById['FIA_BASE_04']
if ($fiaAirport.oil.initialBarrels -ne 32 -or $fiaAirport.oil.homeDeliveryBarrelsPerHour -ne 32) { $errors.Add('FIA Airport Command must start with 32 oil barrels and receive 32 per owned hour.') }
$fiaPolicy = Get-Content -LiteralPath (Join-Path $ProjectRoot 'config\fia-director.json') -Raw | ConvertFrom-Json
if ($fiaPolicy.initialHeavyReserve.replenishes -ne $false) { $errors.Add('FIA heavy reserve must be finite and non-replenishing.') }
if ($fiaPolicy.initialHeavyReserve.oilBarrels -ne 32 -or $fiaPolicy.initialHeavyReserve.maximumHeavyItems -ne 2) { $errors.Add('FIA opening reserve must fund exactly two heavy-item choices with 32 oil barrels.') }
if ($fiaPolicy.heavyReplacementCutoff.existingAssetsPersistUntilLost -ne $true) { $errors.Add('Existing FIA heavy assets must persist until lost.') }
if ($fiaPolicy.serverFixedSupplyCosts.mineOrIed -ge $fiaPolicy.serverFixedSupplyCosts.factionLauncher) { $errors.Add('FIA mines/IEDs must remain cheaper than faction launchers.') }

if ($errors.Count -gt 0) {
    $errors | ForEach-Object { Write-Error $_ }
    exit 1
}

[pscustomobject]@{
    Result      = 'PASS'
    Projects    = $expectedProjects.Count
    ScriptFiles = $scriptFiles.Count
    JsonFiles   = $jsonFiles.Count
    Note        = 'Static syntax/manifest/policy validation only; this is not a Workbench compile or live test.'
}
