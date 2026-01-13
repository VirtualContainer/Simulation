#include "Weather.h"
#include "Engine/DirectionalLight.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/SkyAtmosphereComponent.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Components/PostProcessComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialParameterCollectionInstance.h"
#include "Materials/MaterialParameterCollection.h"
#include "Engine/World.h"
#include "TimerManager.h"
#include "Math/UnrealMathUtility.h"




AClimateManager::AClimateManager()
{
    PrimaryActorTick.bCanEverTick = true;

    // 创建Niagara组件
    RainEffect = CreateDefaultSubobject<UNiagaraComponent>(TEXT("RainEffect"));
    SnowEffect = CreateDefaultSubobject<UNiagaraComponent>(TEXT("SnowEffect"));
    FogEffect = CreateDefaultSubobject<UNiagaraComponent>(TEXT("FogEffect"));
    FallingLeavesEffect = CreateDefaultSubobject<UNiagaraComponent>(TEXT("FallingLeavesEffect"));
    PollenEffect = CreateDefaultSubobject<UNiagaraComponent>(TEXT("PollenEffect"));
    LightningEffect = CreateDefaultSubobject<UNiagaraComponent>(TEXT("LightningEffect"));

    RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
    RainEffect->SetupAttachment(RootComponent);
    SnowEffect->SetupAttachment(RootComponent);
    FogEffect->SetupAttachment(RootComponent);
    FallingLeavesEffect->SetupAttachment(RootComponent);
    PollenEffect->SetupAttachment(RootComponent);
    LightningEffect->SetupAttachment(RootComponent);
}

void AClimateManager::BeginPlay()
{
    Super::BeginPlay();

    InitializeSeasonConfigs();
    InitializeNiagaraComponents();

    TArray<AActor*> FoundActors;
    UGameplayStatics::GetAllActorsOfClass(GetWorld(), ADirectionalLight::StaticClass(), FoundActors);
    if (FoundActors.Num() > 0)
    {
        SunLight = Cast<ADirectionalLight>(FoundActors[0]);
    }

    ApplySeasonalEffects();
}

void AClimateManager::Tick(float DeltaTime)
{
    Super::Tick(DeltaTime);
    GameTime += DeltaTime;
    UpdateSeason(DeltaTime);
    UpdateClimateMetrics(DeltaTime);
    UpdateNiagaraEffects();
    WeatherChangeTimer += DeltaTime;
    if (WeatherChangeTimer >= NextWeatherChangeTime)
    {
        RandomWeatherChange();
        WeatherChangeTimer = 0.0f;
        NextWeatherChangeTime = FMath::RandRange(60.0f, 180.0f);
    }
    ApplySeasonalEffects();
    UpdateGlobalMaterialParameters();
}

void AClimateManager::InitializeSeasonConfigs()
{
    // 春季配置 (3-5月)
    FSeasonConfig SpringConfig;
    SpringConfig.BaseMetrics.Temperature = 18.0f;
    SpringConfig.BaseMetrics.Humidity = 65.0f;
    SpringConfig.BaseMetrics.WindSpeed = 8.0f;
    SpringConfig.BaseMetrics.CloudCoverage = 40.0f;
    SpringConfig.BaseMetrics.Visibility = 15000.0f;
    SpringConfig.SunLightColor = FLinearColor(1.0f, 0.98f, 0.9f);
    SpringConfig.SunLightIntensity = 12.0f;
    SpringConfig.SkyColor = FLinearColor(0.4f, 0.6f, 1.0f);
    SpringConfig.FoliageColor = FLinearColor(0.3f, 0.9f, 0.3f);
    SeasonConfigs.Add(ESeason::Spring, SpringConfig);

    // 夏季配置 (6-8月)
    FSeasonConfig SummerConfig;
    SummerConfig.BaseMetrics.Temperature = 32.0f;
    SummerConfig.BaseMetrics.Humidity = 75.0f;
    SummerConfig.BaseMetrics.WindSpeed = 6.0f;
    SummerConfig.BaseMetrics.CloudCoverage = 30.0f;
    SummerConfig.BaseMetrics.Visibility = 12000.0f;
    SummerConfig.SunLightColor = FLinearColor(1.0f, 0.95f, 0.85f);
    SummerConfig.SunLightIntensity = 18.0f;
    SummerConfig.SkyColor = FLinearColor(0.3f, 0.5f, 1.0f);
    SummerConfig.FoliageColor = FLinearColor(0.2f, 0.7f, 0.2f);
    SeasonConfigs.Add(ESeason::Summer, SummerConfig);

    // 秋季配置 (9-11月)
    FSeasonConfig AutumnConfig;
    AutumnConfig.BaseMetrics.Temperature = 15.0f;
    AutumnConfig.BaseMetrics.Humidity = 60.0f;
    AutumnConfig.BaseMetrics.WindSpeed = 12.0f;
    AutumnConfig.BaseMetrics.CloudCoverage = 50.0f;
    AutumnConfig.BaseMetrics.Visibility = 10000.0f;
    AutumnConfig.SunLightColor = FLinearColor(1.0f, 0.85f, 0.65f);
    AutumnConfig.SunLightIntensity = 10.0f;
    AutumnConfig.SkyColor = FLinearColor(0.5f, 0.55f, 0.8f);
    AutumnConfig.FoliageColor = FLinearColor(0.9f, 0.5f, 0.2f);
    SeasonConfigs.Add(ESeason::Autumn, AutumnConfig);

    // 冬季配置 (12-2月)
    FSeasonConfig WinterConfig;
    WinterConfig.BaseMetrics.Temperature = -2.0f;
    WinterConfig.BaseMetrics.Humidity = 55.0f;
    WinterConfig.BaseMetrics.WindSpeed = 10.0f;
    WinterConfig.BaseMetrics.CloudCoverage = 70.0f;
    WinterConfig.BaseMetrics.Visibility = 8000.0f;
    WinterConfig.SunLightColor = FLinearColor(0.85f, 0.9f, 1.0f);
    WinterConfig.SunLightIntensity = 8.0f;
    WinterConfig.SkyColor = FLinearColor(0.6f, 0.65f, 0.8f);
    WinterConfig.FoliageColor = FLinearColor(0.5f, 0.55f, 0.5f);
    SeasonConfigs.Add(ESeason::Winter, WinterConfig);
}

void AClimateManager::InitializeNiagaraComponents()
{
    // 初始时禁用所有特效
    if (RainEffect) RainEffect->Deactivate();
    if (SnowEffect) SnowEffect->Deactivate();
    if (FogEffect) FogEffect->Deactivate();
    if (FallingLeavesEffect) FallingLeavesEffect->Deactivate();
    if (PollenEffect) PollenEffect->Deactivate();
    if (LightningEffect) LightningEffect->Deactivate();
}

void AClimateManager::UpdateSeason(float DeltaTime)
{
    // 计算当前应该处于哪个季节
    float TotalCycleTime = SeasonDuration * 4.0f;
    float CycleProgress = FMath::Fmod(GameTime, TotalCycleTime);
    int32 SeasonIndex = FMath::FloorToInt(CycleProgress / SeasonDuration);
    ESeason CalculatedSeason = static_cast<ESeason>(SeasonIndex % 4);

    // 如果季节发生变化,开始过渡
    if (CalculatedSeason != CurrentSeason && !bIsTransitioning)
    {
        TransitionToSeason(CalculatedSeason);
    }

    // 处理季节过渡
    if (bIsTransitioning)
    {
        TransitionProgress += DeltaTime / TransitionDuration;

        if (TransitionProgress >= 1.0f)
        {
            TransitionProgress = 1.0f;
            bIsTransitioning = false;
            CurrentSeason = TargetSeason;
        }
    }
}

void AClimateManager::TransitionToSeason(ESeason NewSeason)
{
    PreviousSeason = CurrentSeason;
    TargetSeason = NewSeason;
    bIsTransitioning = true;
    TransitionProgress = 0.0f;
}

void AClimateManager::UpdateClimateMetrics(float DeltaTime)
{
    // 获取当前和目标季节配置
    FSeasonConfig CurrentConfig = SeasonConfigs[CurrentSeason];
    FSeasonConfig TargetConfig = bIsTransitioning ? SeasonConfigs[TargetSeason] : CurrentConfig;

    float BlendAlpha = bIsTransitioning ? TransitionProgress : 0.0f;

    // 基础温度
    float BaseTemp = FMath::Lerp(CurrentConfig.BaseMetrics.Temperature,
        TargetConfig.BaseMetrics.Temperature,
        BlendAlpha);

    // 添加日夜温度 
    float DayNightCycle = FMath::Sin(GameTime * 0.1f) * 4.0f; 

    // 随机天气影响
    float WeatherTempModifier = 0.0f;
    switch (CurrentWeather)
    {
    case EWeatherType::Rainy:
        WeatherTempModifier = -5.0f;
        break;
    case EWeatherType::Snowy:
        WeatherTempModifier = -10.0f;
        break;
    case EWeatherType::Cloudy:
        WeatherTempModifier = -2.0f;
        break;
    case EWeatherType::Clear:
        WeatherTempModifier = 3.0f;
        break;
    }

    CurrentMetrics.Temperature = BaseTemp + DayNightCycle + WeatherTempModifier;

    // 湿度计算(根据温度和天气)
    float BaseHumidity = FMath::Lerp(CurrentConfig.BaseMetrics.Humidity,
        TargetConfig.BaseMetrics.Humidity,
        BlendAlpha);

    // 温度越高,相对湿度变化越大
    float TempHumidityFactor = (CurrentMetrics.Temperature - 20.0f) * 0.5f;

    float WeatherHumidityModifier = 0.0f;
    switch (CurrentWeather)
    {
    case EWeatherType::Rainy:
    case EWeatherType::Snowy:
        WeatherHumidityModifier = 25.0f;
        CurrentMetrics.PrecipitationIntensity = FMath::RandRange(40.0f, 80.0f);
        break;
    case EWeatherType::Foggy:
        WeatherHumidityModifier = 30.0f;
        break;
    case EWeatherType::Clear:
        WeatherHumidityModifier = -15.0f;
        CurrentMetrics.PrecipitationIntensity = 0.0f;
        break;
    default:
        CurrentMetrics.PrecipitationIntensity = 0.0f;
        break;
    }

    CurrentMetrics.Humidity = FMath::Clamp(BaseHumidity + TempHumidityFactor + WeatherHumidityModifier,
        20.0f, 95.0f);

    // 风速(根据季节和天气)
    float BaseWindSpeed = FMath::Lerp(CurrentConfig.BaseMetrics.WindSpeed,
        TargetConfig.BaseMetrics.WindSpeed,
        BlendAlpha);

    float WeatherWindModifier = CurrentWeather == EWeatherType::Stormy ? 15.0f : 0.0f;
    CurrentMetrics.WindSpeed = BaseWindSpeed + WeatherWindModifier + FMath::RandRange(-2.0f, 2.0f);

    // 能见度(受湿度和天气影响)
    float BaseVisibility = FMath::Lerp(CurrentConfig.BaseMetrics.Visibility,
        TargetConfig.BaseMetrics.Visibility,
        BlendAlpha);

    float HumidityVisibilityFactor = (CurrentMetrics.Humidity - 50.0f) * -50.0f;

    float WeatherVisibilityModifier = 0.0f;
    switch (CurrentWeather)
    {
    case EWeatherType::Foggy:
        WeatherVisibilityModifier = -7000.0f;
        break;
    case EWeatherType::Rainy:
    case EWeatherType::Snowy:
        WeatherVisibilityModifier = -4000.0f;
        break;
    }

    CurrentMetrics.Visibility = FMath::Clamp(BaseVisibility + HumidityVisibilityFactor + WeatherVisibilityModifier,
        500.0f, 20000.0f);

    // 云层覆盖率
    CurrentMetrics.CloudCoverage = FMath::Lerp(CurrentConfig.BaseMetrics.CloudCoverage,
        TargetConfig.BaseMetrics.CloudCoverage,
        BlendAlpha);

    // 气压(温度越高气压越低)
    CurrentMetrics.AtmosphericPressure = 1013.25f - (CurrentMetrics.Temperature * 0.5f);
}

void AClimateManager::ApplySeasonalEffects()
{
    if (!SeasonConfigs.Contains(CurrentSeason))
        return;

    FSeasonConfig CurrentConfig = SeasonConfigs[CurrentSeason];
    FSeasonConfig TargetConfig = bIsTransitioning ? SeasonConfigs[TargetSeason] : CurrentConfig;

    float BlendAlpha = bIsTransitioning ? TransitionProgress : 0.0f;

    // 更新光照
    UpdateLighting(CurrentConfig, BlendAlpha);

    // 更新天空
    UpdateSky(CurrentConfig, BlendAlpha);

    // 更新后处理
    UpdatePostProcess(BlendAlpha);
}

void AClimateManager::UpdateLighting(const FSeasonConfig& Config, float Alpha)
{
    if (!SunLight || !SunLight->GetLightComponent())
        return;

    UDirectionalLightComponent* LightComp = SunLight->GetLightComponent();

    FSeasonConfig TargetConfig = bIsTransitioning ? SeasonConfigs[TargetSeason] : Config;

    // 插值光照颜色
    FLinearColor NewColor = FMath::Lerp(Config.SunLightColor, TargetConfig.SunLightColor, Alpha);
    LightComp->SetLightColor(NewColor);

    // 插值光照强度(受温度影响)
    float TempIntensityModifier = (CurrentMetrics.Temperature / 30.0f) * 2.0f;
    float NewIntensity = FMath::Lerp(Config.SunLightIntensity, TargetConfig.SunLightIntensity, Alpha);
    NewIntensity += TempIntensityModifier;
    LightComp->SetIntensity(NewIntensity);
}

void AClimateManager::UpdateSky(const FSeasonConfig& Config, float Alpha)
{
    // 更新天空颜色和大气散射
    // 这里需要根据项目的天空系统进行相应调整
}

void AClimateManager::UpdatePostProcess(float Alpha)
{
    // 根据温度和湿度调整后处理效果
    // 高温:增加饱和度,偏暖色调
    // 低温:降低饱和度,偏冷色调
    // 高湿度:增加模糊,降低对比度
}

void AClimateManager::UpdateNiagaraEffects()
{
    // 降雨特效
    bool bShouldRain = (CurrentWeather == EWeatherType::Rainy || CurrentWeather == EWeatherType::Stormy)
        && CurrentMetrics.Temperature > 0.0f;
    SetEffectActive(RainEffect, bShouldRain);
    if (bShouldRain && RainEffect)
    {
        RainEffect->SetFloatParameter(FName("Intensity"), CurrentMetrics.PrecipitationIntensity);
        RainEffect->SetFloatParameter(FName("WindSpeed"), CurrentMetrics.WindSpeed);
    }

    // 雪花特效
    bool bShouldSnow = CurrentWeather == EWeatherType::Snowy ||
        (CurrentMetrics.Temperature < 0.0f && CurrentMetrics.PrecipitationIntensity > 0.0f);
    SetEffectActive(SnowEffect, bShouldSnow);
    if (bShouldSnow && SnowEffect)
    {
        SnowEffect->SetFloatParameter(FName("Intensity"), CurrentMetrics.PrecipitationIntensity);
        SnowEffect->SetFloatParameter(FName("WindSpeed"), CurrentMetrics.WindSpeed * 0.5f);
    }

    // 雾状特效
    bool bShouldFog = CurrentWeather == EWeatherType::Foggy ||
        (CurrentMetrics.Visibility < 5000.0f && CurrentMetrics.Humidity > 80.0f);
    SetEffectActive(FogEffect, bShouldFog);
    if (bShouldFog && FogEffect)
    {
        float FogDensity = 1.0f - (CurrentMetrics.Visibility / 10000.0f);
        FogEffect->SetFloatParameter(FName("Density"), FogDensity);
        FogEffect->SetFloatParameter(FName("Humidity"), CurrentMetrics.Humidity);
    }

    // 落叶特效
    bool bShouldFallingLeaves = CurrentSeason == ESeason::Autumn && CurrentMetrics.WindSpeed > 5.0f;
    SetEffectActive(FallingLeavesEffect, bShouldFallingLeaves);
    if (bShouldFallingLeaves && FallingLeavesEffect)
    {
        FallingLeavesEffect->SetFloatParameter(FName("WindSpeed"), CurrentMetrics.WindSpeed);
    }

    // 花粉特效
    bool bShouldPollen = CurrentSeason == ESeason::Spring &&
        CurrentMetrics.Temperature > 15.0f &&
        CurrentWeather == EWeatherType::Clear;
    SetEffectActive(PollenEffect, bShouldPollen);

    // 闪电特效
    bool bShouldLightning = CurrentWeather == EWeatherType::Stormy;
    SetEffectActive(LightningEffect, bShouldLightning);
}

void AClimateManager::UpdateGlobalMaterialParameters()
{
    // 通过Material Parameter Collection更新全局材质参数
    // 这会影响场景中所有使用这些参数的材质

    UMaterialParameterCollection* MPC = LoadObject<UMaterialParameterCollection>(
        nullptr,
        TEXT("/Game/Materials/MPC_ClimateSystem")
        );

    if (!MPC || !GetWorld())
        return;

    UMaterialParameterCollectionInstance* MPCInstance = GetWorld()->GetParameterCollectionInstance(MPC);

    if (!MPCInstance)
        return;

    // 设置温度参数
    MPCInstance->SetScalarParameterValue(FName("Temperature"), CurrentMetrics.Temperature);

    // 设置湿度参数
    float WetnessValue = FMath::Clamp((CurrentMetrics.Humidity - 50.0f) / 50.0f, 0.0f, 1.0f);

    // 雨雪天气增强湿润效果
    if (CurrentWeather == EWeatherType::Rainy || CurrentWeather == EWeatherType::Snowy)
    {
        WetnessValue = FMath::Clamp(WetnessValue + (CurrentMetrics.PrecipitationIntensity / 100.0f), 0.0f, 1.0f);
    }

    MPCInstance->SetScalarParameterValue(FName("Wetness"), WetnessValue);

    // 设置霜冻参数 
    float FrostValue = CurrentMetrics.Temperature < 0.0f ?
        FMath::Clamp(-CurrentMetrics.Temperature / 10.0f, 0.0f, 1.0f) : 0.0f;
    MPCInstance->SetScalarParameterValue(FName("Frost"), FrostValue);

    // 设置积雪参数 
    float SnowAccumulation = 0.0f;
    if (CurrentSeason == ESeason::Winter && CurrentMetrics.Temperature < 5.0f)
    {
        static float AccumulatedSnow = 0.0f;
        if (CurrentWeather == EWeatherType::Snowy)
        {
            AccumulatedSnow += 0.01f; // 逐渐累积
        }
        else if (CurrentMetrics.Temperature > 0.0f)
        {
            AccumulatedSnow -= 0.005f; // 融化
        }
        AccumulatedSnow = FMath::Clamp(AccumulatedSnow, 0.0f, 1.0f);
        SnowAccumulation = AccumulatedSnow;
    }
    MPCInstance->SetScalarParameterValue(FName("SnowCoverage"), SnowAccumulation);

    // 设置吹风强度 
    MPCInstance->SetScalarParameterValue(FName("WindStrength"), CurrentMetrics.WindSpeed / 20.0f);
    MPCInstance->SetScalarParameterValue(FName("WindDirection"), CurrentMetrics.WindDirection);

    // 设置季节颜色
    FSeasonConfig CurrentConfig = SeasonConfigs[CurrentSeason];
    MPCInstance->SetVectorParameterValue(FName("SeasonalTint"), CurrentConfig.FoliageColor);

    // 设置大气散射
    float AtmosphericDensity = 1.0f - (CurrentMetrics.Visibility / 20000.0f);
    AtmosphericDensity += (CurrentMetrics.Humidity / 200.0f);
    MPCInstance->SetScalarParameterValue(FName("AtmosphericDensity"), AtmosphericDensity);

    // 设置热浪效果
    float HeatDistortion = CurrentMetrics.Temperature > 30.0f ?
        (CurrentMetrics.Temperature - 30.0f) / 20.0f : 0.0f;
    MPCInstance->SetScalarParameterValue(FName("HeatDistortion"), HeatDistortion);

    // 设置露水效果
    float DewValue = 0.0f;
    float DayProgress = FMath::Fmod(GameTime / 86400.0f, 1.0f); 
    if (DayProgress > 0.2f && DayProgress < 0.3f && CurrentMetrics.Humidity > 70.0f)
    {
        DewValue = (CurrentMetrics.Humidity - 70.0f) / 30.0f;
    }
    MPCInstance->SetScalarParameterValue(FName("Dew"), DewValue);
}

void AClimateManager::SetWeather(EWeatherType NewWeather)
{
    CurrentWeather = NewWeather;
}

void AClimateManager::RandomWeatherChange()
{
    // 根据当前季节随机选择合适的天气
    TArray<EWeatherType> PossibleWeathers;

    switch (CurrentSeason)
    {
    case ESeason::Spring:
        PossibleWeathers = { EWeatherType::Clear, EWeatherType::Cloudy,
                           EWeatherType::Rainy, EWeatherType::Foggy };
        break;
    case ESeason::Summer:
        PossibleWeathers = { EWeatherType::Clear, EWeatherType::Clear,
                           EWeatherType::Cloudy, EWeatherType::Stormy };
        break;
    case ESeason::Autumn:
        PossibleWeathers = { EWeatherType::Cloudy, EWeatherType::Rainy,
                           EWeatherType::Foggy, EWeatherType::Clear };
        break;
    case ESeason::Winter:
        PossibleWeathers = { EWeatherType::Cloudy, EWeatherType::Snowy,
                           EWeatherType::Clear, EWeatherType::Foggy };
        break;
    }

    int32 RandomIndex = FMath::RandRange(0, PossibleWeathers.Num() - 1);
    SetWeather(PossibleWeathers[RandomIndex]);
}

void AClimateManager::SetEffectActive(UNiagaraComponent* Effect, bool bActive)
{
    if (!Effect)
        return;

    if (bActive && !Effect->IsActive())
    {
        Effect->Activate();
    }
    else if (!bActive && Effect->IsActive())
    {
        Effect->Deactivate();
    }
}

float AClimateManager::GetSeasonProgress() const
{
    float SeasonTime = FMath::Fmod(GameTime, SeasonDuration * 4.0f);
    return SeasonTime / SeasonDuration;
}

FString AClimateManager::GetSeasonName() const
{
    switch (CurrentSeason)
    {
    case ESeason::Spring: return TEXT("春季");
    case ESeason::Summer: return TEXT("夏季");
    case ESeason::Autumn: return TEXT("秋季");
    case ESeason::Winter: return TEXT("冬季");
    default: return TEXT("未知");
    }
}

FString AClimateManager::GetWeatherName() const
{
    switch (CurrentWeather)
    {
    case EWeatherType::Clear: return TEXT("晴朗");
    case EWeatherType::Cloudy: return TEXT("多云");
    case EWeatherType::Rainy: return TEXT("雨天");
    case EWeatherType::Snowy: return TEXT("雪天");
    case EWeatherType::Foggy: return TEXT("雾天");
    case EWeatherType::Stormy: return TEXT("暴风雨");
    default: return TEXT("未知");
    }
}