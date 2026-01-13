#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "PhysicalMaterials/PhysicalMaterial.h"
#include "NiagaraComponent.h"
#include "NiagaraSystem.h"
#include "Components/PrimitiveComponent.h"
#include "CollisionEffectSystem.generated.h"

// 物理材质类别枚举
UENUM(BlueprintType)
enum class EMaterialCategory : uint8
{
    Metal UMETA(DisplayName = "金属材料"),
    Polymer UMETA(DisplayName = "聚合物材料"),
    Ceramic UMETA(DisplayName = "陶瓷材料"),
    Composite UMETA(DisplayName = "复合材料"),
    Liquid UMETA(DisplayName = "液体材料"),
    Custom UMETA(DisplayName = "自定义材料")
};

// 碰撞强度等级
UENUM(BlueprintType)
enum class ECollisionIntensity : uint8
{
    VeryLight UMETA(DisplayName = "极轻"),
    Light UMETA(DisplayName = "轻微"),
    Medium UMETA(DisplayName = "中等"),
    Heavy UMETA(DisplayName = "重型"),
    VeryHeavy UMETA(DisplayName = "极重")
};

// 凸包精度级别
UENUM(BlueprintType)
enum class EConvexHullPrecision : uint8
{
    Low UMETA(DisplayName = "低精度"),
    Medium UMETA(DisplayName = "中精度"),
    High UMETA(DisplayName = "高精度"),
    VeryHigh UMETA(DisplayName = "极高精度"),
    Custom UMETA(DisplayName = "自定义")
};

// 材质类别物理属性
USTRUCT(BlueprintType)
struct FMaterialCategoryProperties
{
    GENERATED_BODY()

        // 材质类别
        UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Material")
        EMaterialCategory Category;


    // 密度范围 (kg/m³)
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Material|Physical")
        FVector2D DensityRange;

    // 弹性模量范围 (GPa)
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Material|Physical")
        FVector2D ElasticModulusRange;

    // 屈服强度范围 (MPa)
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Material|Physical")
        FVector2D YieldStrengthRange;

    // 断裂韧性 (MPa·m^0.5)
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Material|Physical")
        FVector2D FractureToughnessRange;

    // 摩擦系数 (0-1)
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Material|Physical")
        float FrictionCoefficient;

    // 恢复系数/弹性系数 (0-1)
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Material|Physical")
        float Restitution;

    // 硬度 (HV维氏硬度)
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Material|Physical")
        FVector2D HardnessRange;

    // 热传导系数 (W/m·K)
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Material|Thermal")
        FVector2D ThermalConductivityRange;

    // 比热容 (J/kg·K)
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Material|Thermal")
        FVector2D SpecificHeatRange;

    // 熔点 (K)
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Material|Thermal")
        FVector2D MeltingPointRange;


    // 延展性指数 (0-1)
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Material|Mechanical")
        float DuctilityIndex;

    // 脆性指数 (0-1)
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Material|Mechanical")
        float BrittlenessIndex;

    // 抗冲击性 (0-1)
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Material|Mechanical")
        float ImpactResistance;

    // 耐磨性 (0-1)
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Material|Mechanical")
        float WearResistance;


    // 是否为流体
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Material|Fluid")
        bool bIsFluid;

    // 动力粘度 (Pa·s)
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Material|Fluid")
        FVector2D DynamicViscosityRange;

    // 表面张力 (N/m)
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Material|Fluid")
        float SurfaceTension;

    // 可压缩性 (1/Pa)
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Material|Fluid")
        float Compressibility;

    // 蒸发率 (0-1)
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Material|Fluid")
        float EvaporationRate;

    // 溶解性 (0-1)
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Material|Fluid")
        float Solubility;


    // 声速 (m/s)
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Material|Acoustic")
        FVector2D SoundVelocityRange;

    // 声阻抗 (kg/(m²·s))
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Material|Acoustic")
        float AcousticImpedance;


    // 自定义浮点属性
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Material|Custom")
        TMap<FName, float> CustomFloatProperties;

    // 自定义向量属性
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Material|Custom")
        TMap<FName, FVector> CustomVectorProperties;

    // 自定义布尔属性
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Material|Custom")
        TMap<FName, bool> CustomBoolProperties;

    // 自定义字符串属性
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Material|Custom")
        TMap<FName, FString> CustomStringProperties;

    FMaterialCategoryProperties()
        : Category(EMaterialCategory::Metal)
        , DensityRange(FVector2D(7000.0f, 8000.0f))
        , ElasticModulusRange(FVector2D(100.0f, 210.0f))
        , YieldStrengthRange(FVector2D(200.0f, 500.0f))
        , FractureToughnessRange(FVector2D(50.0f, 100.0f))
        , FrictionCoefficient(0.6f)
        , Restitution(0.3f)
        , HardnessRange(FVector2D(100.0f, 300.0f))
        , ThermalConductivityRange(FVector2D(50.0f, 400.0f))
        , SpecificHeatRange(FVector2D(400.0f, 500.0f))
        , MeltingPointRange(FVector2D(1000.0f, 1800.0f))
        , DuctilityIndex(0.7f)
        , BrittlenessIndex(0.2f)
        , ImpactResistance(0.6f)
        , WearResistance(0.7f)
        , bIsFluid(false)
        , DynamicViscosityRange(FVector2D(0.001f, 0.01f))
        , SurfaceTension(0.072f)
        , Compressibility(4.5e-10f)
        , EvaporationRate(0.1f)
        , Solubility(0.5f)
        , SoundVelocityRange(FVector2D(4000.0f, 6000.0f))
        , AcousticImpedance(40.0e6f)
    {}
};

// 碰撞特效配置
USTRUCT(BlueprintType)
struct FCollisionEffectConfig
{
    GENERATED_BODY()

    // Niagara粒子系统
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Effects|Particle")
        TSoftObjectPtr<UNiagaraSystem> ParticleEffect;

    // 火花特效
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Effects|Particle")
        TSoftObjectPtr<UNiagaraSystem> SparkEffect;

    // 碎片特效
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Effects|Particle")
        TSoftObjectPtr<UNiagaraSystem> FragmentEffect;

    // 变形粒子
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Effects|Particle")
        TSoftObjectPtr<UNiagaraSystem> DeformationEffect;

    // 材料分层特效
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Effects|Particle")
        TSoftObjectPtr<UNiagaraSystem> DelaminationEffect;

    // 液体飞溅特效
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Effects|Particle")
        TSoftObjectPtr<UNiagaraSystem> SplashEffect;

    // 液体波纹特效
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Effects|Particle")
        TSoftObjectPtr<UNiagaraSystem> RippleEffect;

    // 蒸汽特效(液体高温碰撞)
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Effects|Particle")
        TSoftObjectPtr<UNiagaraSystem> VaporEffect;

    // 音效
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Effects|Sound")
        TSoftObjectPtr<USoundBase> CollisionSound;

    // 贴花(例如划痕、裂纹、凹痕)
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Effects|Decal")
        TSoftObjectPtr<UMaterialInterface> DecalMaterial;

    // 贴花大小
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Effects|Decal")
        FVector DecalSize;

    // 贴花持续时间
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Effects|Decal")
        float DecalLifetime;

    // 粒子生成数量基础值
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Effects|Particle")
        int32 BaseParticleCount;

    // 粒子速度范围
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Effects|Particle")
        FVector2D ParticleVelocityRange;

    // 粒子大小范围
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Effects|Particle")
        FVector2D ParticleSizeRange;

    // 粒子颜色呈现
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Effects|Particle")
        FLinearColor ParticleColor;

    // 粒子温度
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Effects|Particle")
        float ParticleTemperature;

    FCollisionEffectConfig()
        : DecalSize(FVector(10.0f, 10.0f, 10.0f))
        , DecalLifetime(30.0f)
        , BaseParticleCount(50)
        , ParticleVelocityRange(FVector2D(100.0f, 500.0f))
        , ParticleSizeRange(FVector2D(0.5f, 2.0f))
        , ParticleColor(FLinearColor::White)
        , ParticleTemperature(1000.0f)
    {}
};

// 凸包配置参数
USTRUCT(BlueprintType)
struct FConvexHullConfig
{
    GENERATED_BODY()

        // 精度级别
        UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "ConvexHull|Basic")
        EConvexHullPrecision Precision;

    // 最大顶点数
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "ConvexHull|Basic")
        int32 MaxVertexCount;

    // 简化容差 (0-1)
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "ConvexHull|Optimization")
        float SimplificationTolerance;

    // 最小体积阈值 (立方米)
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "ConvexHull|Optimization")
        float MinVolumeThreshold;

    // 最小边长阈值
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "ConvexHull|Optimization")
        float MinEdgeLengthThreshold;

    // 是否使用多凸包分解(适用于复杂不规则体)
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "ConvexHull|Advanced")
        bool bUseMultiConvexDecomposition;

    // 最大凸包数量(多凸包分解时)
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "ConvexHull|Advanced")
        int32 MaxConvexHulls;

    // 凹度阈值 (用于判断是否需要分解, 0-1)
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "ConvexHull|Advanced")
        float ConcavityThreshold;

    // 是否启用自适应采样(根据曲率调整采样密度)
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "ConvexHull|Advanced")
        bool bAdaptiveSampling;

    // 自适应采样曲率阈值
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "ConvexHull|Advanced")
        float CurvatureThreshold;

    // 是否合并近似共面的面
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "ConvexHull|Optimization")
        bool bMergePlanarFaces;

    // 共面角度容差(度)
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "ConvexHull|Optimization")
        float PlanarAngleTolerance;

    FConvexHullConfig()
        : Precision(EConvexHullPrecision::Medium)
        , MaxVertexCount(32)
        , SimplificationTolerance(0.01f)
        , MinVolumeThreshold(0.001f)
        , MinEdgeLengthThreshold(0.1f)
        , bUseMultiConvexDecomposition(false)
        , MaxConvexHulls(8)
        , ConcavityThreshold(0.1f)
        , bAdaptiveSampling(true)
        , CurvatureThreshold(0.5f)
        , bMergePlanarFaces(true)
        , PlanarAngleTolerance(5.0f)
    {}
};

// 碰撞数据结构
USTRUCT(BlueprintType)
struct FCollisionData
{
    GENERATED_BODY()

        // 碰撞位置
        UPROPERTY(BlueprintReadWrite, Category = "Collision|Basic")
        FVector ImpactPoint;

    // 碰撞法线
    UPROPERTY(BlueprintReadWrite, Category = "Collision|Basic")
        FVector ImpactNormal;

    // 碰撞速度 (m/s)
    UPROPERTY(BlueprintReadWrite, Category = "Collision|Physics")
        float ImpactVelocity;

    // 碰撞冲量 (N·s)
    UPROPERTY(BlueprintReadWrite, Category = "Collision|Physics")
        float ImpactImpulse;

    // 碰撞能量 (J)
    UPROPERTY(BlueprintReadWrite, Category = "Collision|Physics")
        float CollisionEnergy;

    // 碰撞强度
    UPROPERTY(BlueprintReadWrite, Category = "Collision|Classification")
        ECollisionIntensity Intensity;

    // 涉及的两个组件
    UPROPERTY(BlueprintReadWrite, Category = "Collision|Components")
        UPrimitiveComponent* Component1;

    UPROPERTY(BlueprintReadWrite, Category = "Collision|Components")
        UPrimitiveComponent* Component2;

    // 材质类别
    UPROPERTY(BlueprintReadWrite, Category = "Collision|Materials")
        EMaterialCategory MaterialCategory1;

    UPROPERTY(BlueprintReadWrite, Category = "Collision|Materials")
        EMaterialCategory MaterialCategory2;

    // 接触面积 (m²)
    UPROPERTY(BlueprintReadWrite, Category = "Collision|Contact")
        float ContactArea;

    // 碰撞角度 (度)
    UPROPERTY(BlueprintReadWrite, Category = "Collision|Contact")
        float CollisionAngle;

    // 接触时间 (秒)
    UPROPERTY(BlueprintReadWrite, Category = "Collision|Contact")
        float ContactDuration;

    // 相对速度矢量
    UPROPERTY(BlueprintReadWrite, Category = "Collision|Physics")
        FVector RelativeVelocity;

    FCollisionData()
        : ImpactPoint(FVector::ZeroVector)
        , ImpactNormal(FVector::UpVector)
        , ImpactVelocity(0.0f)
        , ImpactImpulse(0.0f)
        , CollisionEnergy(0.0f)
        , Intensity(ECollisionIntensity::Light)
        , Component1(nullptr)
        , Component2(nullptr)
        , MaterialCategory1(EMaterialCategory::Metal)
        , MaterialCategory2(EMaterialCategory::Metal)
        , ContactArea(0.0f)
        , CollisionAngle(0.0f)
        , ContactDuration(0.0f)
        , RelativeVelocity(FVector::ZeroVector)
    {}
};

// 凸包顶点数据
USTRUCT(BlueprintType)
struct FConvexHullData
{
    GENERATED_BODY()

        // 顶点数组
        UPROPERTY(BlueprintReadWrite, Category = "ConvexHull|Geometry")
        TArray<FVector> Vertices;

    // 面索引数组 
    UPROPERTY(BlueprintReadWrite, Category = "ConvexHull|Geometry")
        TArray<int32> Indices;

    // 面法线数组
    UPROPERTY(BlueprintReadWrite, Category = "ConvexHull|Geometry")
        TArray<FVector> FaceNormals;

    // 边数据 (每条边两个顶点)
    UPROPERTY(BlueprintReadWrite, Category = "ConvexHull|Geometry")
        TArray<FVector> Edges;

    // 体积 (m³)
    UPROPERTY(BlueprintReadWrite, Category = "ConvexHull|Properties")
        float Volume;

    // 表面积 (m²)
    UPROPERTY(BlueprintReadWrite, Category = "ConvexHull|Properties")
        float SurfaceArea;

    // 质心
    UPROPERTY(BlueprintReadWrite, Category = "ConvexHull|Properties")
        FVector Centroid;

    // 惯性张量
    UPROPERTY(BlueprintReadWrite, Category = "ConvexHull|Properties")
        FMatrix InertiaTensor;

    // 包围球半径
    UPROPERTY(BlueprintReadWrite, Category = "ConvexHull|Properties")
        float BoundingSphereRadius;

    FConvexHullData()
        : Volume(0.0f)
        , SurfaceArea(0.0f)
        , Centroid(FVector::ZeroVector)
        , InertiaTensor(FMatrix::Identity)
        , BoundingSphereRadius(0.0f)
    {}
};

UCLASS()
class SIMULATION_API ACollisionEffectSystem : public AActor
{
    GENERATED_BODY()

public:
    ACollisionEffectSystem();

protected:
    virtual void BeginPlay() override;

public:
    virtual void Tick(float DeltaTime) override;

    // ==================== 材质类别定义与配置 ====================

    // 五大材质类别属性配置
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Materials")
        TMap<EMaterialCategory, FMaterialCategoryProperties> MaterialCategoryProperties;

    // 材质类别组合的碰撞特效映射 (Category1+Category2 -> Effect)
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Materials|Effects")
        TMap<FString, FCollisionEffectConfig> CategoryCollisionEffects;

    // 物理材质到材质类别的映射
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Materials|Mapping")
        TMap<UPhysicalMaterial*, EMaterialCategory> PhysicalMaterialToCategoryMap;

    // 组件到材质类别的映射(运行时覆盖)
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Materials|Mapping")
        TMap<UPrimitiveComponent*, EMaterialCategory> ComponentMaterialOverride;

    // ==================== 材质扩展系统 ====================

    // 自定义材质类别注册表
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Materials|Extension")
        TMap<FName, FMaterialCategoryProperties> CustomMaterialCategories;

    // 材质类别继承关系 (子类别 -> 父类别)
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Materials|Extension")
        TMap<FName, EMaterialCategory> MaterialInheritance;

    // 材质类别标签系统 (用于分组和检索)
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Materials|Extension")
        TMap<FName, TArray<FName>> MaterialTags;

    // 动态属性访问器缓存
    UPROPERTY()
        TMap<FName, TMap<FName, float>> RuntimePropertyCache;



    // 全局凸包配置
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "ConvexHull")
        FConvexHullConfig GlobalConvexConfig;

    // 每个材质类别的凸包配置(可选覆盖)
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "ConvexHull")
        TMap<EMaterialCategory, FConvexHullConfig> CategoryConvexConfig;

    // 每个物体的凸包配置覆盖
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "ConvexHull")
        TMap<UPrimitiveComponent*, FConvexHullConfig> PerObjectConvexConfig;

    // 凸包缓存
    UPROPERTY()
        TMap<UPrimitiveComponent*, FConvexHullData> ConvexHullCache;

    // 多凸包分解缓存
    UPROPERTY()
        TMap<UPrimitiveComponent*, TArray<FConvexHullData>> MultiConvexHullCache;


    // 最小碰撞速度阈值 (m/s)
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Collision|Thresholds")
        float MinCollisionVelocity;

    // 最小冲量阈值 (N·s)
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Collision|Thresholds")
        float MinImpulseThreshold;

    // 最小碰撞能量阈值 (J)
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Collision|Thresholds")
        float MinEnergyThreshold;

    // 是否启用精确碰撞点检测
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Collision|Detection")
        bool bUsePreciseCollisionPoint;

    // 是否启用凸包碰撞检测
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Collision|Detection")
        bool bUseConvexHullCollision;

    // 是否启用连续碰撞检测(CCD)
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Collision|Detection")
        bool bUseContinuousCollisionDetection;

    // 碰撞历史记录大小
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Collision|History")
        int32 CollisionHistorySize;

    // ==================== 特效控制 ====================

    // 是否启用粒子特效
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Effects|Control")
        bool bEnableParticleEffects;

    // 是否启用音效
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Effects|Control")
        bool bEnableSoundEffects;

    // 是否启用贴花
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Effects|Control")
        bool bEnableDecals;

    // 特效强度倍率
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Effects|Control")
        float EffectIntensityMultiplier;

    // 粒子池大小
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Effects|Performance")
        int32 ParticlePoolSize;

    // 最大同时活跃特效数
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Effects|Performance")
        int32 MaxConcurrentEffects;

    // ==================== 调试选项 ====================

    // 是否显示凸包调试线
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Debug|Visualization")
        bool bShowConvexHullDebug;

    // 是否显示碰撞点调试
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Debug|Visualization")
        bool bShowCollisionDebug;

    // 是否显示材质信息
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Debug|Information")
        bool bShowMaterialInfo;

    // 是否显示接触面积
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Debug|Information")
        bool bShowContactArea;

    // 调试显示时间
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Debug|Visualization")
        float DebugDisplayDuration;

    // 是否启用性能统计
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Debug|Performance")
        bool bEnablePerformanceStats;


    // 注册需要监听碰撞的组件
    UFUNCTION(BlueprintCallable, Category = "Collision|Registration")
        void RegisterCollisionComponent(UPrimitiveComponent* Component, EMaterialCategory Category);

    // 取消注册
    UFUNCTION(BlueprintCallable, Category = "Collision|Registration")
        void UnregisterCollisionComponent(UPrimitiveComponent* Component);

    // 生成凸包
    UFUNCTION(BlueprintCallable, Category = "ConvexHull|Generation")
        FConvexHullData GenerateConvexHull(UPrimitiveComponent* Component, const FConvexHullConfig& Config);

    // 生成多凸包分解
    UFUNCTION(BlueprintCallable, Category = "ConvexHull|Generation")
        TArray<FConvexHullData> GenerateMultiConvexHulls(UPrimitiveComponent* Component, const FConvexHullConfig& Config);

    // 计算凸包碰撞
    UFUNCTION(BlueprintCallable, Category = "ConvexHull|Collision")
        bool CalculateConvexHullCollision(const FConvexHullData& Hull1, const FConvexHullData& Hull2,
            FVector& OutContactPoint, FVector& OutContactNormal, float& OutPenetrationDepth);

    // 处理碰撞事件
    UFUNCTION(BlueprintCallable, Category = "Collision|Processing")
        void HandleCollision(const FCollisionData& CollisionData);

    // 生成碰撞特效
    UFUNCTION(BlueprintCallable, Category = "Effects|Generation")
        void SpawnCollisionEffect(const FCollisionData& CollisionData);

    // 获取材质类别
    UFUNCTION(BlueprintPure, Category = "Materials|Query")
        EMaterialCategory GetMaterialCategory(UPrimitiveComponent* Component);

    // 计算碰撞强度
    UFUNCTION(BlueprintPure, Category = "Collision|Calculation")
        ECollisionIntensity CalculateCollisionIntensity(float Velocity, float Impulse, float Energy, float Mass);

    // 获取碰撞特效配置
    UFUNCTION(BlueprintPure, Category = "Effects|Query")
        FCollisionEffectConfig GetCollisionEffectConfig(EMaterialCategory Cat1, EMaterialCategory Cat2);

    // 添加材质类别定义
    UFUNCTION(BlueprintCallable, Category = "Materials|Definition")
        void AddMaterialCategoryDefinition(EMaterialCategory Category, const FMaterialCategoryProperties& Properties);

    // 绑定特效到材质类别组合
    UFUNCTION(BlueprintCallable, Category = "Effects|Binding")
        void BindEffectToCategoryPair(EMaterialCategory Cat1, EMaterialCategory Cat2,
            const FCollisionEffectConfig& EffectConfig);

    // 设置组件材质类别覆盖
    UFUNCTION(BlueprintCallable, Category = "Materials|Override")
        void SetComponentMaterialCategory(UPrimitiveComponent* Component, EMaterialCategory Category);

    // ==================== 材质扩展系统函数 ====================

    // 注册自定义材质类别
    UFUNCTION(BlueprintCallable, Category = "Materials|Extension")
        void RegisterCustomMaterialCategory(FName CategoryName, const FMaterialCategoryProperties& Properties,
            EMaterialCategory ParentCategory);

    // 获取自定义材质属性
    UFUNCTION(BlueprintPure, Category = "Materials|Extension")
        bool GetCustomMaterialProperty(FName CategoryName, FName PropertyName, float& OutValue);

    // 设置自定义材质属性
    UFUNCTION(BlueprintCallable, Category = "Materials|Extension")
        void SetCustomMaterialProperty(FName CategoryName, FName PropertyName, float Value);

    // 添加材质标签
    UFUNCTION(BlueprintCallable, Category = "Materials|Extension")
        void AddMaterialTag(FName CategoryName, FName Tag);

    // 检查材质是否有标签
    UFUNCTION(BlueprintPure, Category = "Materials|Extension")
        bool HasMaterialTag(FName CategoryName, FName Tag);

    // 根据标签查找材质
    UFUNCTION(BlueprintPure, Category = "Materials|Extension")
        TArray<FName> FindMaterialsByTag(FName Tag);

    // 获取材质继承链
    UFUNCTION(BlueprintPure, Category = "Materials|Extension")
        TArray<EMaterialCategory> GetMaterialInheritanceChain(FName CategoryName);

    // 检查液体材质特殊处理
    UFUNCTION(BlueprintPure, Category = "Materials|Liquid")
        bool IsLiquidMaterial(EMaterialCategory Category);

    // 获取液体粘度
    UFUNCTION(BlueprintPure, Category = "Materials|Liquid")
        float GetLiquidViscosity(EMaterialCategory Category, float Temperature);

    // 计算液体飞溅参数
    UFUNCTION(BlueprintCallable, Category = "Materials|Liquid")
        void CalculateLiquidSplashParameters(const FCollisionData& CollisionData,
            int32& OutDropletCount,
            float& OutSplashRadius,
            float& OutSplashHeight);

protected:
    // 初始化材质类别库
    void InitializeMaterialCategoryLibrary();

    // 初始化碰撞特效库
    void InitializeEffectLibrary();

    // 碰撞回调函数响应
    UFUNCTION()
        void OnComponentHit(UPrimitiveComponent* HitComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp,
            FVector NormalImpulse, const FHitResult& Hit);



    // QuickHull 3D主算法
    void QuickHull3D(const TArray<FVector>& Points, FConvexHullData& OutHullData);

    // 计算初始四面体
    void ComputeInitialSimplex(const TArray<FVector>& Points, TArray<int32>& SimplexIndices);

    int32 FindFarthestPoint(const TArray<FVector>& Points, const FVector& PlanePoint, const FVector& PlaneNormal);

    void BuildConvexFaces(const TArray<FVector>& Vertices, TArray<int32>& OutIndices, TArray<FVector>& OutNormals);

    void SimplifyConvexHull(FConvexHullData& HullData, float Tolerance);

    void MultiConvexDecomposition(const TArray<FVector>& Vertices, const TArray<int32>& Indices,
        const FConvexHullConfig& Config, TArray<FConvexHullData>& OutHulls);

    float CalculateConvexVolume(const FConvexHullData& HullData);
    float CalculateConvexSurfaceArea(const FConvexHullData& HullData);
    FVector CalculateConvexCentroid(const FConvexHullData& HullData);
    FMatrix CalculateInertiaTensor(const FConvexHullData& HullData, float Density);

    // GJK (Gilbert-Johnson-Keerthi) 碰撞检测算法
    bool GJKCollisionDetection(const FConvexHullData& Hull1, const FConvexHullData& Hull2,
        FVector& OutContactPoint);

    // EPA (Expanding Polytope Algorithm) 穿透深度算法
    bool EPAPenetrationDepth(const FConvexHullData& Hull1, const FConvexHullData& Hull2,
        FVector& OutContactNormal, float& OutDepth);

    // SAT (Separating Axis Theorem) 分离轴定理检测
    bool SATCollisionTest(const FConvexHullData& Hull1, const FConvexHullData& Hull2);

    // 支撑点函数(用于GJK)
    FVector GetSupportPoint(const FConvexHullData& Hull, const FVector& Direction);

    // Minkowski差
    FVector MinkowskiDifference(const FConvexHullData& Hull1, const FConvexHullData& Hull2, const FVector& Direction);


    // 生成材质类别特定的碰撞键
    FString GenerateCategoryCollisionKey(EMaterialCategory Cat1, EMaterialCategory Cat2);

    // 播放碰撞音效
    void PlayCollisionSound(const FCollisionData& CollisionData, const FCollisionEffectConfig& EffectConfig);

    // 生成碰撞贴花
    void SpawnCollisionDecal(const FCollisionData& CollisionData, const FCollisionEffectConfig& EffectConfig);

    // 生成Niagara粒子特效
    void SpawnNiagaraEffect(const FCollisionData& CollisionData, const FCollisionEffectConfig& EffectConfig);

    // 根据材质类别选择特效类型
    UNiagaraSystem* SelectEffectByMaterialCategory(const FCollisionEffectConfig& Config,
        EMaterialCategory Cat1, EMaterialCategory Cat2);

    // 计算特效参数(基于物理数据)
    void CalculateEffectParameters(const FCollisionData& CollisionData,
        int32& OutParticleCount,
        float& OutParticleVelocity,
        FLinearColor& OutColor);


    // 绘制凸包调试信息
    void DrawConvexHullDebug(const FConvexHullData& HullData, const FTransform& Transform, FColor Color);

    // 绘制碰撞调试信息
    void DrawCollisionDebug(const FCollisionData& CollisionData);

    // 绘制材质信息
    void DrawMaterialInfo(const FCollisionData& CollisionData);

    // 绘制接触面积
    void DrawContactArea(const FCollisionData& CollisionData);

    // ==================== 工具函数 ====================

    // 从组件提取顶点数据
    bool ExtractVerticesFromComponent(UPrimitiveComponent* Component, TArray<FVector>& OutVertices);

    // 计算接触面积
    float CalculateContactArea(const FVector& ImpactPoint, const FVector& ImpactNormal,
        UPrimitiveComponent* Comp1, UPrimitiveComponent* Comp2);

    // 计算碰撞能量
    float CalculateCollisionEnergy(float Mass, float Velocity);

    // 液体碰撞特殊处理
    void HandleLiquidCollision(const FCollisionData& CollisionData);

    // 生成液体飞溅效果
    void SpawnLiquidSplashEffect(const FCollisionData& CollisionData, const FCollisionEffectConfig& EffectConfig);

    // 计算液体表面张力影响
    FVector CalculateSurfaceTensionForce(const FVector& ImpactPoint, float SurfaceTension);

private:
    // 已注册的组件列表
    UPROPERTY()
        TArray<UPrimitiveComponent*> RegisteredComponents;

    // 碰撞历史
    TArray<FCollisionData> CollisionHistory;

    // Niagara组件池
    UPROPERTY()
        TArray<UNiagaraComponent*> ParticlePool;

    // 当前活跃特效数量
    int32 ActiveEffectCount;

    // 性能统计
    int32 TotalCollisions;
    float AverageCollisionProcessTime;
    float AverageConvexHullGenerationTime;
};