
#include "CollisionEffectSystem.h"
#include "Engine/World.h"
#include "DrawDebugHelpers.h"
#include "Kismet/GameplayStatics.h"
#include "Components/DecalComponent.h"
#include "Sound/SoundBase.h"
#include "PhysicsEngine/BodyInstance.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"

ACollisionEffectSystem::ACollisionEffectSystem()
{
    PrimaryActorTick.bCanEverTick = true;

    // 初始化默认值
    MinCollisionVelocity = 0.5f;
    MinImpulseThreshold = 10.0f;
    MinEnergyThreshold = 1.0f;

    bUsePreciseCollisionPoint = true;
    bUseConvexHullCollision = true;
    bUseContinuousCollisionDetection = false;
    CollisionHistorySize = 100;

    bEnableParticleEffects = true;
    bEnableSoundEffects = true;
    bEnableDecals = true;
    EffectIntensityMultiplier = 1.0f;
    ParticlePoolSize = 50;
    MaxConcurrentEffects = 20;

    bShowConvexHullDebug = false;
    bShowCollisionDebug = false;
    bShowMaterialInfo = false;
    bShowContactArea = false;
    DebugDisplayDuration = 2.0f;
    bEnablePerformanceStats = false;

    ActiveEffectCount = 0;
    TotalCollisions = 0;
    AverageCollisionProcessTime = 0.0f;
    AverageConvexHullGenerationTime = 0.0f;
}

void ACollisionEffectSystem::BeginPlay()
{
    Super::BeginPlay();

    InitializeMaterialCategoryLibrary();
    InitializeEffectLibrary();

    // 预创建粒子池
    for (int32 i = 0; i < ParticlePoolSize; ++i)
    {
        UNiagaraComponent* ParticleComp = NewObject<UNiagaraComponent>(this);
        if (ParticleComp)
        {
            ParticleComp->SetupAttachment(RootComponent);
            ParticleComp->RegisterComponent();
            ParticleComp->Deactivate();
            ParticlePool.Add(ParticleComp);
        }
    }
}

void ACollisionEffectSystem::Tick(float DeltaTime)
{
    Super::Tick(DeltaTime);

    // 更新性能统计
    if (bEnablePerformanceStats && TotalCollisions > 0)
    {
        GEngine->AddOnScreenDebugMessage(-1, 0.0f, FColor::Cyan,
            FString::Printf(TEXT("Total Collisions: %d | Avg Process Time: %.2fms | Avg ConvexHull Time: %.2fms"),
                TotalCollisions, AverageCollisionProcessTime, AverageConvexHullGenerationTime));
    }
}


void ACollisionEffectSystem::InitializeMaterialCategoryLibrary()
{
    // 金属材料
    FMaterialCategoryProperties MetalProps;
    MetalProps.Category = EMaterialCategory::Metal;
    MetalProps.DensityRange = FVector2D(2700.0f, 11340.0f); 
    MetalProps.ElasticModulusRange = FVector2D(70.0f, 210.0f); // GPa
    MetalProps.YieldStrengthRange = FVector2D(100.0f, 1500.0f); // MPa
    MetalProps.FractureToughnessRange = FVector2D(20.0f, 100.0f);
    MetalProps.FrictionCoefficient = 0.6f;
    MetalProps.Restitution = 0.3f;
    MetalProps.HardnessRange = FVector2D(50.0f, 600.0f);
    MetalProps.ThermalConductivityRange = FVector2D(50.0f, 429.0f);
    MetalProps.SpecificHeatRange = FVector2D(380.0f, 900.0f);
    MetalProps.MeltingPointRange = FVector2D(600.0f, 3700.0f);
    MetalProps.DuctilityIndex = 0.8f;
    MetalProps.BrittlenessIndex = 0.1f;
    MetalProps.ImpactResistance = 0.7f;
    MetalProps.WearResistance = 0.8f;
    MetalProps.bIsFluid = false;
    MetalProps.SoundVelocityRange = FVector2D(3000.0f, 6400.0f);
    MetalProps.AcousticImpedance = 45.0e6f;
    MaterialCategoryProperties.Add(EMaterialCategory::Metal, MetalProps);

    // 聚合物材料
    FMaterialCategoryProperties PolymerProps;
    PolymerProps.Category = EMaterialCategory::Polymer;
    PolymerProps.DensityRange = FVector2D(900.0f, 1400.0f);
    PolymerProps.ElasticModulusRange = FVector2D(0.01f, 5.0f);
    PolymerProps.YieldStrengthRange = FVector2D(10.0f, 100.0f);
    PolymerProps.FractureToughnessRange = FVector2D(1.0f, 5.0f);
    PolymerProps.FrictionCoefficient = 0.4f;
    PolymerProps.Restitution = 0.5f;
    PolymerProps.HardnessRange = FVector2D(10.0f, 80.0f);
    PolymerProps.ThermalConductivityRange = FVector2D(0.1f, 0.5f);
    PolymerProps.SpecificHeatRange = FVector2D(1000.0f, 2500.0f);
    PolymerProps.MeltingPointRange = FVector2D(350.0f, 550.0f);
    PolymerProps.DuctilityIndex = 0.9f;
    PolymerProps.BrittlenessIndex = 0.05f;
    PolymerProps.ImpactResistance = 0.6f;
    PolymerProps.WearResistance = 0.5f;
    PolymerProps.bIsFluid = false;
    PolymerProps.SoundVelocityRange = FVector2D(1000.0f, 2500.0f);
    PolymerProps.AcousticImpedance = 2.0e6f;
    MaterialCategoryProperties.Add(EMaterialCategory::Polymer, PolymerProps);

    // 陶瓷材料
    FMaterialCategoryProperties CeramicProps;
    CeramicProps.Category = EMaterialCategory::Ceramic;
    CeramicProps.DensityRange = FVector2D(2300.0f, 6000.0f);
    CeramicProps.ElasticModulusRange = FVector2D(150.0f, 450.0f);
    CeramicProps.YieldStrengthRange = FVector2D(500.0f, 5000.0f);
    CeramicProps.FractureToughnessRange = FVector2D(2.0f, 10.0f);
    CeramicProps.FrictionCoefficient = 0.7f;
    CeramicProps.Restitution = 0.2f;
    CeramicProps.HardnessRange = FVector2D(800.0f, 2500.0f);
    CeramicProps.ThermalConductivityRange = FVector2D(2.0f, 30.0f);
    CeramicProps.SpecificHeatRange = FVector2D(500.0f, 1000.0f);
    CeramicProps.MeltingPointRange = FVector2D(1500.0f, 3000.0f);
    CeramicProps.DuctilityIndex = 0.05f;
    CeramicProps.BrittlenessIndex = 0.95f;
    CeramicProps.ImpactResistance = 0.3f;
    CeramicProps.WearResistance = 0.9f;
    CeramicProps.bIsFluid = false;
    CeramicProps.SoundVelocityRange = FVector2D(4000.0f, 8000.0f);
    CeramicProps.AcousticImpedance = 30.0e6f;
    MaterialCategoryProperties.Add(EMaterialCategory::Ceramic, CeramicProps);

    // 复合材料
    FMaterialCategoryProperties CompositeProps;
    CompositeProps.Category = EMaterialCategory::Composite;
    CompositeProps.DensityRange = FVector2D(1200.0f, 2500.0f);
    CompositeProps.ElasticModulusRange = FVector2D(10.0f, 200.0f);
    CompositeProps.YieldStrengthRange = FVector2D(200.0f, 1500.0f);
    CompositeProps.FractureToughnessRange = FVector2D(30.0f, 80.0f);
    CompositeProps.FrictionCoefficient = 0.5f;
    CompositeProps.Restitution = 0.4f;
    CompositeProps.HardnessRange = FVector2D(100.0f, 400.0f);
    CompositeProps.ThermalConductivityRange = FVector2D(0.5f, 50.0f);
    CompositeProps.SpecificHeatRange = FVector2D(800.0f, 1500.0f);
    CompositeProps.MeltingPointRange = FVector2D(400.0f, 2000.0f);
    CompositeProps.DuctilityIndex = 0.5f;
    CompositeProps.BrittlenessIndex = 0.4f;
    CompositeProps.ImpactResistance = 0.8f;
    CompositeProps.WearResistance = 0.7f;
    CompositeProps.bIsFluid = false;
    CompositeProps.SoundVelocityRange = FVector2D(2000.0f, 5000.0f);
    CompositeProps.AcousticImpedance = 10.0e6f;
    MaterialCategoryProperties.Add(EMaterialCategory::Composite, CompositeProps);

    // 液体材料
    FMaterialCategoryProperties LiquidProps;
    LiquidProps.Category = EMaterialCategory::Liquid;
    LiquidProps.DensityRange = FVector2D(700.0f, 1260.0f); 
    LiquidProps.ElasticModulusRange = FVector2D(0.0f, 2.2f); 
    LiquidProps.YieldStrengthRange = FVector2D(0.0f, 0.0f); 
    LiquidProps.FractureToughnessRange = FVector2D(0.0f, 0.0f);
    LiquidProps.FrictionCoefficient = 0.05f;
    LiquidProps.Restitution = 0.1f;
    LiquidProps.HardnessRange = FVector2D(0.0f, 0.0f);
    LiquidProps.ThermalConductivityRange = FVector2D(0.1f, 0.6f);
    LiquidProps.SpecificHeatRange = FVector2D(1500.0f, 4200.0f);
    LiquidProps.MeltingPointRange = FVector2D(200.0f, 400.0f);
    LiquidProps.DuctilityIndex = 1.0f;
    LiquidProps.BrittlenessIndex = 0.0f;
    LiquidProps.ImpactResistance = 0.1f;
    LiquidProps.WearResistance = 0.0f;
    LiquidProps.bIsFluid = true;
    LiquidProps.DynamicViscosityRange = FVector2D(0.0003f, 1.5f); 
    LiquidProps.SurfaceTension = 0.072f; 
    LiquidProps.Compressibility = 4.5e-10f;
    LiquidProps.EvaporationRate = 0.1f;
    LiquidProps.Solubility = 1.0f;
    LiquidProps.SoundVelocityRange = FVector2D(1000.0f, 1500.0f);
    LiquidProps.AcousticImpedance = 1.5e6f;
    MaterialCategoryProperties.Add(EMaterialCategory::Liquid, LiquidProps);
}

void ACollisionEffectSystem::InitializeEffectLibrary()
{
    // 为常见材质组合配置特效
    // 金属-金属碰撞
    FCollisionEffectConfig MetalMetalEffect;
    MetalMetalEffect.BaseParticleCount = 100;
    MetalMetalEffect.ParticleVelocityRange = FVector2D(200.0f, 800.0f);
    MetalMetalEffect.ParticleSizeRange = FVector2D(0.3f, 1.0f);
    MetalMetalEffect.ParticleColor = FLinearColor(1.0f, 0.8f, 0.3f); 
    MetalMetalEffect.ParticleTemperature = 1500.0f;
    MetalMetalEffect.DecalSize = FVector(5.0f, 5.0f, 5.0f);
    MetalMetalEffect.DecalLifetime = 60.0f;
    BindEffectToCategoryPair(EMaterialCategory::Metal, EMaterialCategory::Metal, MetalMetalEffect);

    // 陶瓷-陶瓷碰撞
    FCollisionEffectConfig CeramicCeramicEffect;
    CeramicCeramicEffect.BaseParticleCount = 150;
    CeramicCeramicEffect.ParticleVelocityRange = FVector2D(100.0f, 600.0f);
    CeramicCeramicEffect.ParticleSizeRange = FVector2D(0.5f, 2.5f);
    CeramicCeramicEffect.ParticleColor = FLinearColor(0.9f, 0.9f, 0.85f);
    CeramicCeramicEffect.DecalSize = FVector(8.0f, 8.0f, 8.0f);
    BindEffectToCategoryPair(EMaterialCategory::Ceramic, EMaterialCategory::Ceramic, CeramicCeramicEffect);

    // 液体-固体碰撞
    FCollisionEffectConfig LiquidSolidEffect;
    LiquidSolidEffect.BaseParticleCount = 200;
    LiquidSolidEffect.ParticleVelocityRange = FVector2D(50.0f, 400.0f);
    LiquidSolidEffect.ParticleSizeRange = FVector2D(0.2f, 1.5f);
    LiquidSolidEffect.ParticleColor = FLinearColor(0.3f, 0.5f, 0.9f, 0.6f);
    LiquidSolidEffect.DecalSize = FVector(15.0f, 15.0f, 1.0f);
    LiquidSolidEffect.DecalLifetime = 10.0f;
    BindEffectToCategoryPair(EMaterialCategory::Liquid, EMaterialCategory::Metal, LiquidSolidEffect);
    BindEffectToCategoryPair(EMaterialCategory::Liquid, EMaterialCategory::Ceramic, LiquidSolidEffect);
    BindEffectToCategoryPair(EMaterialCategory::Liquid, EMaterialCategory::Polymer, LiquidSolidEffect);
}

// ==================== 注册与映射函数 ====================

void ACollisionEffectSystem::RegisterCollisionComponent(UPrimitiveComponent* Component, EMaterialCategory Category)
{
    if (!Component)
        return;

    if (!RegisteredComponents.Contains(Component))
    {
        RegisteredComponents.Add(Component);
        Component->OnComponentHit.AddDynamic(this, &ACollisionEffectSystem::OnComponentHit);
    }

    SetComponentMaterialCategory(Component, Category);

    // 生成凸包
    if (bUseConvexHullCollision && !ConvexHullCache.Contains(Component))
    {
        FConvexHullConfig Config = GlobalConvexConfig;
        if (CategoryConvexConfig.Contains(Category))
        {
            Config = CategoryConvexConfig[Category];
        }

        FConvexHullData HullData = GenerateConvexHull(Component, Config);
        ConvexHullCache.Add(Component, HullData);
    }
}

void ACollisionEffectSystem::UnregisterCollisionComponent(UPrimitiveComponent* Component)
{
    if (!Component)
        return;

    RegisteredComponents.Remove(Component);
    Component->OnComponentHit.RemoveDynamic(this, &ACollisionEffectSystem::OnComponentHit);
    ConvexHullCache.Remove(Component);
    MultiConvexHullCache.Remove(Component);
}

void ACollisionEffectSystem::SetComponentMaterialCategory(UPrimitiveComponent* Component, EMaterialCategory Category)
{
    if (Component)
    {
        ComponentMaterialOverride.Add(Component, Category);
    }
}

EMaterialCategory ACollisionEffectSystem::GetMaterialCategory(UPrimitiveComponent* Component)
{
    if (!Component)
        return EMaterialCategory::Metal;

    // 优先使用组件覆盖
    if (ComponentMaterialOverride.Contains(Component))
    {
        return ComponentMaterialOverride[Component];
    }

    // 尝试从物理材质获取
    UPhysicalMaterial* PhysMat = Component->GetBodyInstance()->GetSimplePhysicalMaterial();
    if (PhysMat && PhysicalMaterialToCategoryMap.Contains(PhysMat))
    {
        return PhysicalMaterialToCategoryMap[PhysMat];
    }

    return EMaterialCategory::Metal; // 默认
}


FConvexHullData ACollisionEffectSystem::GenerateConvexHull(UPrimitiveComponent* Component, const FConvexHullConfig& Config)
{
    float StartTime = FPlatformTime::Seconds();

    FConvexHullData HullData;

    if (!Component)
        return HullData;

    // 提取顶点
    TArray<FVector> Vertices;
    if (!ExtractVerticesFromComponent(Component, Vertices))
        return HullData;

    if (Vertices.Num() < 4)
        return HullData;

    // 执行QuickHull算法
    QuickHull3D(Vertices, HullData);

    // 根据配置简化
    if (Config.SimplificationTolerance > 0.0f)
    {
        SimplifyConvexHull(HullData, Config.SimplificationTolerance);
    }

    // 计算几何属性
    HullData.Volume = CalculateConvexVolume(HullData);
    HullData.SurfaceArea = CalculateConvexSurfaceArea(HullData);
    HullData.Centroid = CalculateConvexCentroid(HullData);

    // 计算包围球
    float MaxDistSq = 0.0f;
    for (const FVector& Vertex : HullData.Vertices)
    {
        float DistSq = (Vertex - HullData.Centroid).SizeSquared();
        if (DistSq > MaxDistSq)
            MaxDistSq = DistSq;
    }
    HullData.BoundingSphereRadius = FMath::Sqrt(MaxDistSq);

    // 更新性能统计
    float ElapsedTime = (FPlatformTime::Seconds() - StartTime) * 1000.0f;
    AverageConvexHullGenerationTime = (AverageConvexHullGenerationTime * TotalCollisions + ElapsedTime) / (TotalCollisions + 1);

    return HullData;
}

void ACollisionEffectSystem::QuickHull3D(const TArray<FVector>& Points, FConvexHullData& OutHullData)
{
    if (Points.Num() < 4)
        return;

    // 1. 计算初始四面体
    TArray<int32> SimplexIndices;
    ComputeInitialSimplex(Points, SimplexIndices);

    if (SimplexIndices.Num() < 4)
        return;

    // 2. 构建初始面
    TArray<FVector> TempVertices;
    for (int32 Idx : SimplexIndices)
    {
        TempVertices.Add(Points[Idx]);
    }

    // 3. 递归构建凸包
    TArray<int32> Indices;
    TArray<FVector> Normals;
    BuildConvexFaces(TempVertices, Indices, Normals);

    OutHullData.Vertices = TempVertices;
    OutHullData.Indices = Indices;
    OutHullData.FaceNormals = Normals;
}

void ACollisionEffectSystem::ComputeInitialSimplex(const TArray<FVector>& Points, TArray<int32>& SimplexIndices)
{
    if (Points.Num() < 4)
        return;

    // 找到X方向最远的两点
    int32 MinX = 0, MaxX = 0;
    for (int32 i = 1; i < Points.Num(); ++i)
    {
        if (Points[i].X < Points[MinX].X) MinX = i;
        if (Points[i].X > Points[MaxX].X) MaxX = i;
    }

    SimplexIndices.Add(MinX);
    SimplexIndices.Add(MaxX);

    // 找到距离这条线最远的点
    FVector LineDir = (Points[MaxX] - Points[MinX]).GetSafeNormal();
    float MaxDist = 0.0f;
    int32 FarthestIdx = 0;

    for (int32 i = 0; i < Points.Num(); ++i)
    {
        if (i == MinX || i == MaxX) continue;

        FVector ToPoint = Points[i] - Points[MinX];
        float Dist = FVector::CrossProduct(ToPoint, LineDir).Size();
        if (Dist > MaxDist)
        {
            MaxDist = Dist;
            FarthestIdx = i;
        }
    }

    SimplexIndices.Add(FarthestIdx);

    // 找到距离这个三角形平面最远的点
    FVector Normal = FVector::CrossProduct(
        Points[SimplexIndices[1]] - Points[SimplexIndices[0]],
        Points[SimplexIndices[2]] - Points[SimplexIndices[0]]
    ).GetSafeNormal();

    MaxDist = 0.0f;
    FarthestIdx = 0;

    for (int32 i = 0; i < Points.Num(); ++i)
    {
        if (SimplexIndices.Contains(i)) continue;

        float Dist = FMath::Abs(FVector::DotProduct(Points[i] - Points[SimplexIndices[0]], Normal));
        if (Dist > MaxDist)
        {
            MaxDist = Dist;
            FarthestIdx = i;
        }
    }

    SimplexIndices.Add(FarthestIdx);
}

void ACollisionEffectSystem::BuildConvexFaces(const TArray<FVector>& Vertices, TArray<int32>& OutIndices, TArray<FVector>& OutNormals)
{
    // 简化版：构建四面体的四个面
    if (Vertices.Num() < 4)
        return;

    // 面1: 0-1-2
    OutIndices.Add(0); OutIndices.Add(1); OutIndices.Add(2);
    FVector N1 = FVector::CrossProduct(Vertices[1] - Vertices[0], Vertices[2] - Vertices[0]).GetSafeNormal();
    OutNormals.Add(N1);

    // 面2: 0-2-3
    OutIndices.Add(0); OutIndices.Add(2); OutIndices.Add(3);
    FVector N2 = FVector::CrossProduct(Vertices[2] - Vertices[0], Vertices[3] - Vertices[0]).GetSafeNormal();
    OutNormals.Add(N2);

    // 面3: 0-3-1
    OutIndices.Add(0); OutIndices.Add(3); OutIndices.Add(1);
    FVector N3 = FVector::CrossProduct(Vertices[3] - Vertices[0], Vertices[1] - Vertices[0]).GetSafeNormal();
    OutNormals.Add(N3);

    // 面4: 1-3-2
    OutIndices.Add(1); OutIndices.Add(3); OutIndices.Add(2);
    FVector N4 = FVector::CrossProduct(Vertices[3] - Vertices[1], Vertices[2] - Vertices[1]).GetSafeNormal();
    OutNormals.Add(N4);
}

void ACollisionEffectSystem::SimplifyConvexHull(FConvexHullData& HullData, float Tolerance)
{
    // 简化算法：移除距离质心过近的顶点
    TArray<FVector> SimplifiedVertices;
    FVector Centroid = CalculateConvexCentroid(HullData);
    float MinDistSq = Tolerance * Tolerance;

    for (const FVector& Vertex : HullData.Vertices)
    {
        bool bKeep = true;
        for (const FVector& Existing : SimplifiedVertices)
        {
            if ((Vertex - Existing).SizeSquared() < MinDistSq)
            {
                bKeep = false;
                break;
            }
        }

        if (bKeep)
        {
            SimplifiedVertices.Add(Vertex);
        }
    }

    HullData.Vertices = SimplifiedVertices;
}

float ACollisionEffectSystem::CalculateConvexVolume(const FConvexHullData& HullData)
{
    if (HullData.Indices.Num() < 3)
        return 0.0f;

    float Volume = 0.0f;
    FVector Centroid = CalculateConvexCentroid(HullData);

    // 对每个三角形面计算四面体体积
    for (int32 i = 0; i < HullData.Indices.Num(); i += 3)
    {
        FVector V0 = HullData.Vertices[HullData.Indices[i]];
        FVector V1 = HullData.Vertices[HullData.Indices[i + 1]];
        FVector V2 = HullData.Vertices[HullData.Indices[i + 2]];

        FVector A = V0 - Centroid;
        FVector B = V1 - Centroid;
        FVector C = V2 - Centroid;

        Volume += FMath::Abs(FVector::DotProduct(A, FVector::CrossProduct(B, C))) / 6.0f;
    }

    return Volume;
}

float ACollisionEffectSystem::CalculateConvexSurfaceArea(const FConvexHullData& HullData)
{
    float Area = 0.0f;

    for (int32 i = 0; i < HullData.Indices.Num(); i += 3)
    {
        FVector V0 = HullData.Vertices[HullData.Indices[i]];
        FVector V1 = HullData.Vertices[HullData.Indices[i + 1]];
        FVector V2 = HullData.Vertices[HullData.Indices[i + 2]];

        FVector Edge1 = V1 - V0;
        FVector Edge2 = V2 - V0;

        Area += FVector::CrossProduct(Edge1, Edge2).Size() * 0.5f;
    }

    return Area;
}

FVector ACollisionEffectSystem::CalculateConvexCentroid(const FConvexHullData& HullData)
{
    if (HullData.Vertices.Num() == 0)
        return FVector::ZeroVector;

    FVector Sum = FVector::ZeroVector;
    for (const FVector& Vertex : HullData.Vertices)
    {
        Sum += Vertex;
    }

    return Sum / HullData.Vertices.Num();
}

// ==================== 碰撞检测算法 ====================

bool ACollisionEffectSystem::GJKCollisionDetection(const FConvexHullData& Hull1, const FConvexHullData& Hull2, FVector& OutContactPoint)
{
    // GJK算法简化实现
    FVector Direction = (Hull2.Centroid - Hull1.Centroid).GetSafeNormal();
    TArray<FVector> Simplex;

    // 初始化单纯形
    FVector Support = MinkowskiDifference(Hull1, Hull2, Direction);
    Simplex.Add(Support);
    Direction = -Support;

    // 迭代最多32次
    for (int32 Iter = 0; Iter < 32; ++Iter)
    {
        Support = MinkowskiDifference(Hull1, Hull2, Direction);

        if (FVector::DotProduct(Support, Direction) < 0)
        {
            return false; // 无碰撞
        }

        Simplex.Add(Support);

        // 检查原点是否在单纯形内
        if (Simplex.Num() >= 4)
        {
            OutContactPoint = FVector::ZeroVector;
            for (const FVector& V : Simplex)
            {
                OutContactPoint += V;
            }
            OutContactPoint /= Simplex.Num();
            return true;
        }
    }

    return false;
}

FVector ACollisionEffectSystem::MinkowskiDifference(const FConvexHullData& Hull1, const FConvexHullData& Hull2, const FVector& Direction)
{
    FVector Support1 = GetSupportPoint(Hull1, Direction);
    FVector Support2 = GetSupportPoint(Hull2, -Direction);
    return Support1 - Support2;
}

FVector ACollisionEffectSystem::GetSupportPoint(const FConvexHullData& Hull, const FVector& Direction)
{
    if (Hull.Vertices.Num() == 0)
        return FVector::ZeroVector;

    float MaxDot = -FLT_MAX;
    FVector SupportPoint = Hull.Vertices[0];

    for (const FVector& Vertex : Hull.Vertices)
    {
        float Dot = FVector::DotProduct(Vertex, Direction);
        if (Dot > MaxDot)
        {
            MaxDot = Dot;
            SupportPoint = Vertex;
        }
    }

    return SupportPoint;
}

// ==================== 碰撞处理 ====================

void ACollisionEffectSystem::OnComponentHit(UPrimitiveComponent* HitComponent, AActor* OtherActor,
    UPrimitiveComponent* OtherComp, FVector NormalImpulse, const FHitResult& Hit)
{
    if (!HitComponent || !OtherComp)
        return;

    float StartTime = FPlatformTime::Seconds();

    // 构建碰撞数据
    FCollisionData CollisionData;
    CollisionData.ImpactPoint = Hit.ImpactPoint;
    CollisionData.ImpactNormal = Hit.ImpactNormal;
    CollisionData.Component1 = HitComponent;
    CollisionData.Component2 = OtherComp;

    // 计算碰撞物理量
    FVector RelVel = HitComponent->GetPhysicsLinearVelocity() - OtherComp->GetPhysicsLinearVelocity();
    CollisionData.RelativeVelocity = RelVel;
    CollisionData.ImpactVelocity = RelVel.Size();
    CollisionData.ImpactImpulse = NormalImpulse.Size();

    float Mass1 = HitComponent->GetMass();
    float Mass2 = OtherComp->GetMass();
    CollisionData.CollisionEnergy = CalculateCollisionEnergy(Mass1, CollisionData.ImpactVelocity);

    // 计算碰撞角度
    CollisionData.CollisionAngle = FMath::Acos(FVector::DotProduct(RelVel.GetSafeNormal(), Hit.ImpactNormal));
    CollisionData.CollisionAngle = FMath::RadiansToDegrees(CollisionData.CollisionAngle);

    // 获取材质类别
    CollisionData.MaterialCategory1 = GetMaterialCategory(HitComponent);
    CollisionData.MaterialCategory2 = GetMaterialCategory(OtherComp);

    // 计算碰撞强度
    CollisionData.Intensity = CalculateCollisionIntensity(
        CollisionData.ImpactVelocity,
        CollisionData.ImpactImpulse,
        CollisionData.CollisionEnergy,
        Mass1
    );

    // 阈值检查
    if (CollisionData.ImpactVelocity < MinCollisionVelocity ||
        CollisionData.ImpactImpulse < MinImpulseThreshold)
    {
        return;
    }

    // 计算接触面积
    CollisionData.ContactArea = CalculateContactArea(Hit.ImpactPoint, Hit.ImpactNormal, HitComponent, OtherComp);

    // 处理碰撞
    HandleCollision(CollisionData);

    // 特殊处理液体碰撞
    if (IsLiquidMaterial(CollisionData.MaterialCategory1) || IsLiquidMaterial(CollisionData.MaterialCategory2))
    {
        HandleLiquidCollision(CollisionData);
    }

    // 更新统计
    TotalCollisions++;
    float ElapsedTime = (FPlatformTime::Seconds() - StartTime) * 1000.0f;
    AverageCollisionProcessTime = (AverageCollisionProcessTime * (TotalCollisions - 1) + ElapsedTime) / TotalCollisions;

    // 添加到历史
    if (CollisionHistory.Num() >= CollisionHistorySize)
    {
        CollisionHistory.RemoveAt(0);
    }
    CollisionHistory.Add(CollisionData);
}

void ACollisionEffectSystem::HandleCollision(const FCollisionData& CollisionData)
{
    // 生成特效
    SpawnCollisionEffect(CollisionData);

    // 调试显示
    if (bShowCollisionDebug)
    {
        DrawCollisionDebug(CollisionData);
    }

    if (bShowMaterialInfo)
    {
        DrawMaterialInfo(CollisionData);
    }

    if (bShowContactArea)
    {
        DrawContactArea(CollisionData);
    }
}

ECollisionIntensity ACollisionEffectSystem::CalculateCollisionIntensity(float Velocity, float Impulse, float Energy, float Mass)
{
    // 综合评估碰撞强度
    float IntensityScore = (Velocity / 10.0f) + (Impulse / 1000.0f) + (Energy / 100.0f);

    if (IntensityScore < 1.0f)
        return ECollisionIntensity::VeryLight;
    else if (IntensityScore < 3.0f)
        return ECollisionIntensity::Light;
    else if (IntensityScore < 7.0f)
        return ECollisionIntensity::Medium;
    else if (IntensityScore < 15.0f)
        return ECollisionIntensity::Heavy;
    else
        return ECollisionIntensity::VeryHeavy;
}

void ACollisionEffectSystem::SpawnCollisionEffect(const FCollisionData& CollisionData)
{
    if (ActiveEffectCount >= MaxConcurrentEffects)
        return;

    FCollisionEffectConfig EffectConfig = GetCollisionEffectConfig(
        CollisionData.MaterialCategory1,
        CollisionData.MaterialCategory2
    );

    // 生成粒子特效
    if (bEnableParticleEffects)
    {
        SpawnNiagaraEffect(CollisionData, EffectConfig);
    }

    // 播放音效
    if (bEnableSoundEffects && EffectConfig.CollisionSound.IsValid())
    {
        PlayCollisionSound(CollisionData, EffectConfig);
    }

    // 生成贴花
    if (bEnableDecals && EffectConfig.DecalMaterial.IsValid())
    {
        SpawnCollisionDecal(CollisionData, EffectConfig);
    }
}

void ACollisionEffectSystem::SpawnNiagaraEffect(const FCollisionData& CollisionData, const FCollisionEffectConfig& EffectConfig)
{
    // 选择合适的特效系统
    UNiagaraSystem* EffectSystem = SelectEffectByMaterialCategory(
        EffectConfig,
        CollisionData.MaterialCategory1,
        CollisionData.MaterialCategory2
    );

    if (!EffectSystem)
        return;

    // 从池中获取组件
    UNiagaraComponent* ParticleComp = nullptr;
    for (UNiagaraComponent* Comp : ParticlePool)
    {
        if (!Comp->IsActive())
        {
            ParticleComp = Comp;
            break;
        }
    }

    if (!ParticleComp)
        return;

    // 计算特效参数
    int32 ParticleCount;
    float ParticleVelocity;
    FLinearColor Color;
    CalculateEffectParameters(CollisionData, ParticleCount, ParticleVelocity, Color);

    // 应用强度倍率
    ParticleCount = FMath::RoundToInt(ParticleCount * EffectIntensityMultiplier);

    // 设置特效位置和参数
    ParticleComp->SetWorldLocation(CollisionData.ImpactPoint);
    ParticleComp->SetAsset(EffectSystem);
    ParticleComp->SetFloatParameter(FName("ParticleCount"), ParticleCount);
    ParticleComp->SetFloatParameter(FName("Velocity"), ParticleVelocity);
    ParticleComp->SetVectorParameter(FName("Direction"), CollisionData.ImpactNormal);
    ParticleComp->SetColorParameter(FName("Color"), Color);
    ParticleComp->Activate(true);

    ActiveEffectCount++;

    // 设置自动失活
    GetWorld()->GetTimerManager().SetTimerForNextTick([this, ParticleComp]()
        {
            if (ParticleComp && ParticleComp->IsActive())
            {
                GetWorld()->GetTimerManager().SetTimer(
                    FTimerHandle(),
                    [this, ParticleComp]()
                    {
                        if (ParticleComp)
                        {
                            ParticleComp->Deactivate();
                            ActiveEffectCount--;
                        }
                    },
                    3.0f,
                        false
                        );
            }
        });
}

UNiagaraSystem* ACollisionEffectSystem::SelectEffectByMaterialCategory(const FCollisionEffectConfig& Config,
    EMaterialCategory Cat1, EMaterialCategory Cat2)
{
    // 根据材质类别选择特效
    if ((Cat1 == EMaterialCategory::Metal && Cat2 == EMaterialCategory::Metal) ||
        (Cat1 == EMaterialCategory::Metal && Cat2 == EMaterialCategory::Ceramic))
    {
        return Config.SparkEffect.LoadSynchronous();
    }
    else if (Cat1 == EMaterialCategory::Ceramic || Cat2 == EMaterialCategory::Ceramic)
    {
        return Config.FragmentEffect.LoadSynchronous();
    }
    else if (Cat1 == EMaterialCategory::Polymer || Cat2 == EMaterialCategory::Polymer)
    {
        return Config.DeformationEffect.LoadSynchronous();
    }
    else if (Cat1 == EMaterialCategory::Composite || Cat2 == EMaterialCategory::Composite)
    {
        return Config.DelaminationEffect.LoadSynchronous();
    }
    else if (Cat1 == EMaterialCategory::Liquid || Cat2 == EMaterialCategory::Liquid)
    {
        return Config.SplashEffect.LoadSynchronous();
    }

    return Config.ParticleEffect.LoadSynchronous();
}

void ACollisionEffectSystem::CalculateEffectParameters(const FCollisionData& CollisionData,
    int32& OutParticleCount, float& OutParticleVelocity, FLinearColor& OutColor)
{
    // 根据碰撞强度计算参数
    float IntensityMultiplier = 1.0f;
    switch (CollisionData.Intensity)
    {
    case ECollisionIntensity::VeryLight: IntensityMultiplier = 0.3f; break;
    case ECollisionIntensity::Light: IntensityMultiplier = 0.6f; break;
    case ECollisionIntensity::Medium: IntensityMultiplier = 1.0f; break;
    case ECollisionIntensity::Heavy: IntensityMultiplier = 1.5f; break;
    case ECollisionIntensity::VeryHeavy: IntensityMultiplier = 2.0f; break;
    }

    OutParticleCount = FMath::RoundToInt(50.0f * IntensityMultiplier);
    OutParticleVelocity = CollisionData.ImpactVelocity * IntensityMultiplier;

    // 根据材质设置颜色
    if (CollisionData.MaterialCategory1 == EMaterialCategory::Metal)
    {
        OutColor = FLinearColor(1.0f, 0.8f, 0.3f); // 金属火花
    }
    else if (CollisionData.MaterialCategory1 == EMaterialCategory::Ceramic)
    {
        OutColor = FLinearColor(0.9f, 0.9f, 0.85f); // 陶瓷白色
    }
    else if (CollisionData.MaterialCategory1 == EMaterialCategory::Liquid)
    {
        OutColor = FLinearColor(0.3f, 0.5f, 0.9f, 0.6f); // 液体蓝色
    }
    else
    {
        OutColor = FLinearColor::White;
    }
}

void ACollisionEffectSystem::PlayCollisionSound(const FCollisionData& CollisionData, const FCollisionEffectConfig& EffectConfig)
{
    if (USoundBase* Sound = EffectConfig.CollisionSound.LoadSynchronous())
    {
        float VolumeMultiplier = FMath::Clamp(CollisionData.ImpactVelocity / 10.0f, 0.1f, 1.0f);
        UGameplayStatics::PlaySoundAtLocation(
            GetWorld(),
            Sound,
            CollisionData.ImpactPoint,
            VolumeMultiplier
        );
    }
}

void ACollisionEffectSystem::SpawnCollisionDecal(const FCollisionData& CollisionData, const FCollisionEffectConfig& EffectConfig)
{
    if (UMaterialInterface* DecalMat = EffectConfig.DecalMaterial.LoadSynchronous())
    {
        UDecalComponent* Decal = UGameplayStatics::SpawnDecalAtLocation(
            GetWorld(),
            DecalMat,
            EffectConfig.DecalSize,
            CollisionData.ImpactPoint,
            CollisionData.ImpactNormal.Rotation(),
            EffectConfig.DecalLifetime
        );

        if (Decal)
        {
            Decal->SetFadeScreenSize(0.001f);
        }
    }
}

FCollisionEffectConfig ACollisionEffectSystem::GetCollisionEffectConfig(EMaterialCategory Cat1, EMaterialCategory Cat2)
{
    FString Key = GenerateCategoryCollisionKey(Cat1, Cat2);

    if (CategoryCollisionEffects.Contains(Key))
    {
        return CategoryCollisionEffects[Key];
    }

    // 返回默认配置
    return FCollisionEffectConfig();
}

FString ACollisionEffectSystem::GenerateCategoryCollisionKey(EMaterialCategory Cat1, EMaterialCategory Cat2)
{
    // 确保顺序一致
    int32 C1 = (int32)Cat1;
    int32 C2 = (int32)Cat2;
    if (C1 > C2)
    {
        Swap(C1, C2);
    }

    return FString::Printf(TEXT("%d_%d"), C1, C2);
}

void ACollisionEffectSystem::BindEffectToCategoryPair(EMaterialCategory Cat1, EMaterialCategory Cat2,
    const FCollisionEffectConfig& EffectConfig)
{
    FString Key = GenerateCategoryCollisionKey(Cat1, Cat2);
    CategoryCollisionEffects.Add(Key, EffectConfig);
}

// ==================== 液体材质特殊处理 ====================

bool ACollisionEffectSystem::IsLiquidMaterial(EMaterialCategory Category)
{
    if (!MaterialCategoryProperties.Contains(Category))
        return false;

    return MaterialCategoryProperties[Category].bIsFluid;
}

void ACollisionEffectSystem::HandleLiquidCollision(const FCollisionData& CollisionData)
{
    // 液体碰撞需要特殊的飞溅效果
    FCollisionEffectConfig EffectConfig = GetCollisionEffectConfig(
        CollisionData.MaterialCategory1,
        CollisionData.MaterialCategory2
    );

    SpawnLiquidSplashEffect(CollisionData, EffectConfig);
}

void ACollisionEffectSystem::SpawnLiquidSplashEffect(const FCollisionData& CollisionData, const FCollisionEffectConfig& EffectConfig)
{
    // 计算飞溅参数
    int32 DropletCount;
    float SplashRadius;
    float SplashHeight;
    CalculateLiquidSplashParameters(CollisionData, DropletCount, SplashRadius, SplashHeight);

    // 生成飞溅特效
    if (UNiagaraSystem* SplashSystem = EffectConfig.SplashEffect.LoadSynchronous())
    {
        UNiagaraComponent* SplashComp = UNiagaraFunctionLibrary::SpawnSystemAtLocation(
            GetWorld(),
            SplashSystem,
            CollisionData.ImpactPoint,
            FRotator::ZeroRotator
        );

        if (SplashComp)
        {
            SplashComp->SetIntParameter(FName("DropletCount"), DropletCount);
            SplashComp->SetFloatParameter(FName("SplashRadius"), SplashRadius);
            SplashComp->SetFloatParameter(FName("SplashHeight"), SplashHeight);
            SplashComp->SetVectorParameter(FName("ImpactNormal"), CollisionData.ImpactNormal);
        }
    }

    // 生成波纹特效
    if (UNiagaraSystem* RippleSystem = EffectConfig.RippleEffect.LoadSynchronous())
    {
        UNiagaraFunctionLibrary::SpawnSystemAtLocation(
            GetWorld(),
            RippleSystem,
            CollisionData.ImpactPoint,
            FRotator::ZeroRotator
        );
    }
}

void ACollisionEffectSystem::CalculateLiquidSplashParameters(const FCollisionData& CollisionData,
    int32& OutDropletCount, float& OutSplashRadius, float& OutSplashHeight)
{
    // 基于冲击速度和能量计算飞溅参数
    OutDropletCount = FMath::RoundToInt(CollisionData.ImpactVelocity * 10.0f);
    OutDropletCount = FMath::Clamp(OutDropletCount, 20, 500);

    OutSplashRadius = CollisionData.ImpactVelocity * 0.5f;
    OutSplashRadius = FMath::Clamp(OutSplashRadius, 10.0f, 200.0f);

    OutSplashHeight = CollisionData.ImpactVelocity * 0.3f;
    OutSplashHeight = FMath::Clamp(OutSplashHeight, 5.0f, 100.0f);

    // 根据碰撞角度调整
    float AngleFactor = FMath::Sin(FMath::DegreesToRadians(CollisionData.CollisionAngle));
    OutSplashRadius *= AngleFactor;
}

float ACollisionEffectSystem::GetLiquidViscosity(EMaterialCategory Category, float Temperature)
{
    if (!MaterialCategoryProperties.Contains(Category))
        return 0.001f;

    FMaterialCategoryProperties Props = MaterialCategoryProperties[Category];
    if (!Props.bIsFluid)
        return 0.001f;

    // 简化的Andrade方程: η = A * exp(B/T)
    float BaseViscosity = (Props.DynamicViscosityRange.X + Props.DynamicViscosityRange.Y) * 0.5f;
    float TemperatureFactor = FMath::Exp(1000.0f / (Temperature + 273.15f));

    return BaseViscosity * TemperatureFactor;
}

// ==================== 材质扩展系统 ====================

void ACollisionEffectSystem::RegisterCustomMaterialCategory(FName CategoryName,
    const FMaterialCategoryProperties& Properties,
    EMaterialCategory ParentCategory)
{
    CustomMaterialCategories.Add(CategoryName, Properties);
    MaterialInheritance.Add(CategoryName, ParentCategory);
}

bool ACollisionEffectSystem::GetCustomMaterialProperty(FName CategoryName, FName PropertyName, float& OutValue)
{
    if (!CustomMaterialCategories.Contains(CategoryName))
        return false;

    FMaterialCategoryProperties& Props = CustomMaterialCategories[CategoryName];

    if (Props.CustomFloatProperties.Contains(PropertyName))
    {
        OutValue = Props.CustomFloatProperties[PropertyName];
        return true;
    }

    return false;
}

void ACollisionEffectSystem::SetCustomMaterialProperty(FName CategoryName, FName PropertyName, float Value)
{
    if (!CustomMaterialCategories.Contains(CategoryName))
        return;

    CustomMaterialCategories[CategoryName].CustomFloatProperties.Add(PropertyName, Value);

    if (!RuntimePropertyCache.Contains(CategoryName))
    {
        RuntimePropertyCache.Add(CategoryName, TMap<FName, float>());
    }
    RuntimePropertyCache[CategoryName].Add(PropertyName, Value);
}

void ACollisionEffectSystem::AddMaterialTag(FName CategoryName, FName Tag)
{
    if (!MaterialTags.Contains(CategoryName))
    {
        MaterialTags.Add(CategoryName, TArray<FName>());
    }

    MaterialTags[CategoryName].AddUnique(Tag);
}

bool ACollisionEffectSystem::HasMaterialTag(FName CategoryName, FName Tag)
{
    if (!MaterialTags.Contains(CategoryName))
        return false;

    return MaterialTags[CategoryName].Contains(Tag);
}

TArray<FName> ACollisionEffectSystem::FindMaterialsByTag(FName Tag)
{
    TArray<FName> Results;

    for (const auto& Pair : MaterialTags)
    {
        if (Pair.Value.Contains(Tag))
        {
            Results.Add(Pair.Key);
        }
    }

    return Results;
}

TArray<EMaterialCategory> ACollisionEffectSystem::GetMaterialInheritanceChain(FName CategoryName)
{
    TArray<EMaterialCategory> Chain;

    if (MaterialInheritance.Contains(CategoryName))
    {
        Chain.Add(MaterialInheritance[CategoryName]);
    }

    return Chain;
}

// ==================== 工具函数 ====================

bool ACollisionEffectSystem::ExtractVerticesFromComponent(UPrimitiveComponent* Component, TArray<FVector>& OutVertices)
{
    if (!Component)
        return false;

    UStaticMeshComponent* MeshComp = Cast<UStaticMeshComponent>(Component);
    if (!MeshComp || !MeshComp->GetStaticMesh())
        return false;

    UStaticMesh* Mesh = MeshComp->GetStaticMesh();
    if (Mesh->GetRenderData() && Mesh->GetRenderData()->LODResources.Num() > 0)
    {
        const FStaticMeshLODResources& LOD = Mesh->GetRenderData()->LODResources[0];
        const FPositionVertexBuffer& VertexBuffer = LOD.VertexBuffers.PositionVertexBuffer;

        for (uint32 i = 0; i < VertexBuffer.GetNumVertices(); ++i)
        {
            FVector Vertex = FVector(VertexBuffer.VertexPosition(i));
            OutVertices.Add(Component->GetComponentTransform().TransformPosition(Vertex));
        }

        return true;
    }

    return false;
}

float ACollisionEffectSystem::CalculateContactArea(const FVector& ImpactPoint, const FVector& ImpactNormal,
    UPrimitiveComponent* Comp1, UPrimitiveComponent* Comp2)
{
    FVector Extent1 = Comp1->Bounds.BoxExtent;
    FVector Extent2 = Comp2->Bounds.BoxExtent;

    float MinExtent1 = FMath::Min3(Extent1.X, Extent1.Y, Extent1.Z);
    float MinExtent2 = FMath::Min3(Extent2.X, Extent2.Y, Extent2.Z);

    float ContactRadius = FMath::Min(MinExtent1, MinExtent2) * 0.1f;
    return PI * ContactRadius * ContactRadius;
}

float ACollisionEffectSystem::CalculateCollisionEnergy(float Mass, float Velocity)
{
    return 0.5f * Mass * Velocity * Velocity;
}

// ==================== 调试绘制 ====================

void ACollisionEffectSystem::DrawCollisionDebug(const FCollisionData& CollisionData)
{
    DrawDebugSphere(GetWorld(), CollisionData.ImpactPoint, 10.0f, 12, FColor::Red, false, DebugDisplayDuration, 0, 2.0f);
    DrawDebugDirectionalArrow(GetWorld(), CollisionData.ImpactPoint,
        CollisionData.ImpactPoint + CollisionData.ImpactNormal * 50.0f,
        10.0f, FColor::Green, false, DebugDisplayDuration, 0, 2.0f);

    FString DebugText = FString::Printf(TEXT("Vel: %.1f m/s\nImpulse: %.1f N·s\nEnergy: %.1f J"),
        CollisionData.ImpactVelocity,
        CollisionData.ImpactImpulse,
        CollisionData.CollisionEnergy);

    DrawDebugString(GetWorld(), CollisionData.ImpactPoint + FVector(0, 0, 30),
        DebugText, nullptr, FColor::White, DebugDisplayDuration, true);
}

void ACollisionEffectSystem::DrawMaterialInfo(const FCollisionData& CollisionData)
{
    FString Mat1Name = UEnum::GetValueAsString(CollisionData.MaterialCategory1);
    FString Mat2Name = UEnum::GetValueAsString(CollisionData.MaterialCategory2);

    FString MaterialText = FString::Printf(TEXT("Materials:\n%s vs %s"), *Mat1Name, *Mat2Name);

    DrawDebugString(GetWorld(), CollisionData.ImpactPoint + FVector(0, 0, 60),
        MaterialText, nullptr, FColor::Cyan, DebugDisplayDuration, true);
}

void ACollisionEffectSystem::DrawContactArea(const FCollisionData& CollisionData)
{
    float Radius = FMath::Sqrt(CollisionData.ContactArea / PI);
    DrawDebugCircle(GetWorld(), CollisionData.ImpactPoint, Radius,
        32, FColor::Yellow, false, DebugDisplayDuration, 0, 1.0f,
        CollisionData.ImpactNormal.Rotation().Vector(), FVector::RightVector);
}