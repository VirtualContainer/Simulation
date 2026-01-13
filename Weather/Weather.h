#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "NiagaraComponent.h"
#include "NiagaraSystem.h"
#include "ClimateManager.generated.h"

// 季节枚举
UENUM(BlueprintType)
enum class ESeason : uint8
{
    Spring UMETA(DisplayName = "春季"),
    Summer UMETA(DisplayName = "夏季"),
    Autumn UMETA(DisplayName = "秋季"),
    Winter UMETA(DisplayName = "冬季")
};

// 天气类型枚举
UENUM(BlueprintType)
enum class EWeatherType : uint8
{
    Clear UMETA(DisplayName = "晴朗"),
    Cloudy UMETA(DisplayName = "多云"),
    Rainy UMETA(DisplayName = "雨天"),
    Snowy UMETA(DisplayName = "雪天"),
    Foggy UMETA(DisplayName = "雾天"),
    Stormy UMETA(DisplayName = "暴雨")
};

// 气候指标结构体
USTRUCT(BlueprintType)
struct FClimateMetrics
{
    GENERATED_BODY()

        UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Climate")
        float Temperature;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Climate")
        float Humidity;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Climate")
        float WindSpeed;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Climate")
        float WindDirection;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Climate")
        float PrecipitationIntensity;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Climate")
        float Visibility;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Climate")
        float CloudCoverage;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Climate")
        float AtmosphericPressure;

    FClimateMetrics()
        : Temperature(20.0f)
        , Humidity(50.0f)
        , WindSpeed(5.0f)
        , WindDirection(0.0f)
        , PrecipitationIntensity(0.0f)
        , Visibility(10000.0f)
        , CloudCoverage(30.0f)
        , AtmosphericPressure(1013.25f)
    {}
};

// 季节配置结构体
USTRUCT(BlueprintType)
struct FSeasonConfig
{
    GENERATED_BODY()

        UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Season")
        FClimateMetrics BaseMetrics;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Season")
        FLinearColor SunLightColor;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Season")
        float SunLightIntensity;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Season")
        FLinearColor SkyColor;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Season")
        FLinearColor FoliageColor;

    // Niagara特效资源
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Effects")
        TSoftObjectPtr<UNiagaraSystem> ParticleEffect;

    FSeasonConfig()
        : SunLightColor(FLinearColor::White)
        , SunLightIntensity(10.0f)
        , SkyColor(FLinearColor(0.3f, 0.5f, 1.0f))
        , FoliageColor(FLinearColor::Green)
    {}
};

UCLASS()
class SIMULATION_API AClimateManager : public AActor
{
    GENERATED_BODY()

public:
    AClimateManager();

protected:
    virtual void BeginPlay() override;

public:
    virtual void Tick(float DeltaTime) override;

    // 当前季节
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Climate|Season")
        ESeason CurrentSeason;

    // 当前天气
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Climate|Weather")
        EWeatherType CurrentWeather;

    // 当前气候指标
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Climate|Metrics")
        FClimateMetrics CurrentMetrics;

    // 游戏时长(秒) 
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Climate|Time")
        float GameTime;

    // 每个季节的持续时间(秒)
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Climate|Time")
        float SeasonDuration;

    // 季节过渡时间(秒)
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Climate|Time")
        float TransitionDuration;

    

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Climate|Configuration")
        TMap<ESeason, FSeasonConfig> SeasonConfigs;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Climate|Effects")
        UNiagaraComponent* RainEffect;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Climate|Effects")
        UNiagaraComponent* SnowEffect;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Climate|Effects")
        UNiagaraComponent* FogEffect;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Climate|Effects")
        UNiagaraComponent* FallingLeavesEffect;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Climate|Effects")
        UNiagaraComponent* PollenEffect;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Climate|Effects")
        UNiagaraComponent* LightningEffect;


    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Climate|NiagaraSystems")
        TSoftObjectPtr<UNiagaraSystem> RainSystem;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Climate|NiagaraSystems")
        TSoftObjectPtr<UNiagaraSystem> SnowSystem;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Climate|NiagaraSystems")
        TSoftObjectPtr<UNiagaraSystem> FogSystem;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Climate|NiagaraSystems")
        TSoftObjectPtr<UNiagaraSystem> FallingLeavesSystem;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Climate|NiagaraSystems")
        TSoftObjectPtr<UNiagaraSystem> PollenSystem;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Climate|NiagaraSystems")
        TSoftObjectPtr<UNiagaraSystem> LightningSystem;


    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Climate|Environment")
        class ADirectionalLight* SunLight;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Climate|Environment")
        class ASkyAtmosphere* SkyAtmosphere;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Climate|Environment")
        class AExponentialHeightFog* HeightFog;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Climate|Environment")
        class APostProcessVolume* PostProcessVolume;


    // 更新季节
    UFUNCTION(BlueprintCallable, Category = "Climate")
        void UpdateSeason(float DeltaTime);

    // 切换到指定季节
    UFUNCTION(BlueprintCallable, Category = "Climate")
        void TransitionToSeason(ESeason NewSeason);

    // 设置天气
    UFUNCTION(BlueprintCallable, Category = "Climate")
        void SetWeather(EWeatherType NewWeather);

    // 更新气候指标
    UFUNCTION(BlueprintCallable, Category = "Climate")
        void UpdateClimateMetrics(float DeltaTime);

    // 应用季节效果
    UFUNCTION(BlueprintCallable, Category = "Climate")
        void ApplySeasonalEffects();

    // 更新Niagara特效
    UFUNCTION(BlueprintCallable, Category = "Climate")
        void UpdateNiagaraEffects();

    // 获取当前季节进度 (0-1)
    UFUNCTION(BlueprintPure, Category = "Climate")
        float GetSeasonProgress() const;

    // 获取季节名称
    UFUNCTION(BlueprintPure, Category = "Climate")
        FString GetSeasonName() const;

    // 获取天气名称
    UFUNCTION(BlueprintPure, Category = "Climate")
        FString GetWeatherName() const;

protected:

    // 初始化季节配置
    void InitializeSeasonConfigs();

    // 初始化Niagara组件
    void InitializeNiagaraComponents();

    // 更新光照
    void UpdateLighting(const FSeasonConfig& Config, float Alpha);

    // 更新天空
    void UpdateSky(const FSeasonConfig& Config, float Alpha);

    // 更新后处理效果
    void UpdatePostProcess(float Alpha);

    // 计算季节插值
    float CalculateSeasonBlend() const;

    // 随机天气变化
    void RandomWeatherChange();

    // 启用/禁用特定特效
    void SetEffectActive(UNiagaraComponent* Effect, bool bActive);

    // 更新特效参数
    void UpdateEffectParameters(UNiagaraComponent* Effect, const FClimateMetrics& Metrics);

private:
    bool bIsTransitioning;
    float TransitionProgress;
    ESeason PreviousSeason;
    ESeason TargetSeason;

    float WeatherChangeTimer;
    float NextWeatherChangeTime;
};