#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "NavigationSystem.h"
#include "NavMesh/RecastNavMesh.h"
#include "AI/Navigation/NavigationTypes.h"
#include "AdvancedPathfindingSystem.generated.h"

// 前向声明
class UNavigationSystemV1;
class ARecastNavMesh;

// 八叉树节点状态
UENUM(BlueprintType)
enum class EOctreeNodeState : uint8
{
    Empty UMETA(DisplayName = "空节点"),
    Partial UMETA(DisplayName = "部分可通行"),
    Full UMETA(DisplayName = "完全可通行"),
    Blocked UMETA(DisplayName = "完全阻塞")
};

// 寻路层级
UENUM(BlueprintType)
enum class EPathfindingLayer : uint8
{
    Ground UMETA(DisplayName = "地面层"),
    LowAir UMETA(DisplayName = "低空层"),
    MidAir UMETA(DisplayName = "中空层"),
    HighAir UMETA(DisplayName = "高空层"),
    Underground UMETA(DisplayName = "地下层")
};

// 寻路模式
UENUM(BlueprintType)
enum class EPathfindingMode : uint8
{
    Ground UMETA(DisplayName = "地面导航"),
    Flying UMETA(DisplayName = "飞行导航"),
    Swimming UMETA(DisplayName = "游泳导航"),
    Climbing UMETA(DisplayName = "攀爬导航"),
    Hybrid UMETA(DisplayName = "混合导航")
};

// 八叉树节点数据结构
USTRUCT(BlueprintType)
struct FOctreeNode
{
    GENERATED_BODY()

    // 节点边界
    UPROPERTY(BlueprintReadWrite, Category = "Octree")
        FBox Bounds;

    // 节点中心
    UPROPERTY(BlueprintReadWrite, Category = "Octree")
        FVector Center;

    // 节点半径
    UPROPERTY(BlueprintReadWrite, Category = "Octree")
        float HalfSize;

    // 节点深度
    UPROPERTY(BlueprintReadWrite, Category = "Octree")
        int32 Depth;

    // 节点状态
    UPROPERTY(BlueprintReadWrite, Category = "Octree")
        EOctreeNodeState State;

    // 是否为叶子节点
    UPROPERTY(BlueprintReadWrite, Category = "Octree")
        bool bIsLeaf;

    // 子节点索引（8个）
    UPROPERTY(BlueprintReadWrite, Category = "Octree")
        TArray<int32> ChildIndices;

    // 父节点索引
    UPROPERTY(BlueprintReadWrite, Category = "Octree")
        int32 ParentIndex;

    // 相邻节点索引（6个方向：上下前后左右）
    UPROPERTY(BlueprintReadWrite, Category = "Octree")
        TArray<int32> NeighborIndices;

    // 导航网格多边形ID（连接到NavMesh）
    UPROPERTY(BlueprintReadWrite, Category = "Octree")
        TArray<FNavPolyRef> ConnectedNavPolys;

    // 节点成本（用于A*）
    UPROPERTY(BlueprintReadWrite, Category = "Octree")
        float TraversalCost;

    // 节点ID
    UPROPERTY(BlueprintReadWrite, Category = "Octree")
        int32 NodeID;

    FOctreeNode()
        : Bounds(ForceInit)
        , Center(FVector::ZeroVector)
        , HalfSize(0.0f)
        , Depth(0)
        , State(EOctreeNodeState::Empty)
        , bIsLeaf(false)
        , ParentIndex(-1)
        , TraversalCost(1.0f)
        , NodeID(-1)
    {
        ChildIndices.Init(-1, 8);
        NeighborIndices.Init(-1, 6);
    }
};

// 路径节点
USTRUCT(BlueprintType)
struct FPathNode
{
    GENERATED_BODY()

    // 节点位置
    UPROPERTY(BlueprintReadWrite, Category = "Path")
        FVector Location;

    // G成本（从起点到当前节点）
    UPROPERTY(BlueprintReadWrite, Category = "Path")
        float GCost;

    // H成本（从当前节点到终点的启发式估计）
    UPROPERTY(BlueprintReadWrite, Category = "Path")
        float HCost;

    // F成本（G + H）
    UPROPERTY(BlueprintReadWrite, Category = "Path")
        float FCost;

    // 父节点索引
    UPROPERTY(BlueprintReadWrite, Category = "Path")
        int32 ParentIndex;

    // 对应的八叉树节点ID
    UPROPERTY(BlueprintReadWrite, Category = "Path")
        int32 OctreeNodeID;

    // 所属层级
    UPROPERTY(BlueprintReadWrite, Category = "Path")
        EPathfindingLayer Layer;

    // 是否在NavMesh上
    UPROPERTY(BlueprintReadWrite, Category = "Path")
        bool bOnNavMesh;

    FPathNode()
        : Location(FVector::ZeroVector)
        , GCost(0.0f)
        , HCost(0.0f)
        , FCost(0.0f)
        , ParentIndex(-1)
        , OctreeNodeID(-1)
        , Layer(EPathfindingLayer::Ground)
        , bOnNavMesh(false)
    {}
};

// 分层路径结果
USTRUCT(BlueprintType)
struct FHierarchicalPathResult
{
    GENERATED_BODY()

    // 完整路径点
    UPROPERTY(BlueprintReadWrite, Category = "Path")
        TArray<FVector> PathPoints;

    // 路径节点详细信息
    UPROPERTY(BlueprintReadWrite, Category = "Path")
        TArray<FPathNode> PathNodes;

    // 路径总长度
    UPROPERTY(BlueprintReadWrite, Category = "Path")
        float PathLength;

    // 路径总成本
    UPROPERTY(BlueprintReadWrite, Category = "Path")
        float TotalCost;

    // 是否成功找到路径
    UPROPERTY(BlueprintReadWrite, Category = "Path")
        bool bPathFound;

    // 搜索的节点数
    UPROPERTY(BlueprintReadWrite, Category = "Path")
        int32 NodesSearched;

    // 寻路耗时（毫秒）
    UPROPERTY(BlueprintReadWrite, Category = "Path")
        float SearchTime;

    // 使用的层级
    UPROPERTY(BlueprintReadWrite, Category = "Path")
        TArray<EPathfindingLayer> UsedLayers;

    FHierarchicalPathResult()
        : PathLength(0.0f)
        , TotalCost(0.0f)
        , bPathFound(false)
        , NodesSearched(0)
        , SearchTime(0.0f)
    {}
};

// 八叉树配置
USTRUCT(BlueprintType)
struct FOctreeConfig
{
    GENERATED_BODY()

    // 最大深度
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Octree|Config")
        int32 MaxDepth;

    // 最小节点尺寸
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Octree|Config")
        float MinNodeSize;

    // 最大节点尺寸
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Octree|Config")
        float MaxNodeSize;

    // 障碍物检测分辨率
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Octree|Config")
        float ObstacleDetectionResolution;

    // 是否启用自适应细分
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Octree|Config")
        bool bAdaptiveSubdivision;

    // 节点内障碍物占比
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Octree|Config")
        float SubdivisionThreshold;

    FOctreeConfig()
        : MaxDepth(8)
        , MinNodeSize(50.0f)
        , MaxNodeSize(10000.0f)
        , ObstacleDetectionResolution(50.0f)
        , bAdaptiveSubdivision(true)
        , SubdivisionThreshold(0.3f)
    {}
};

// A*搜索配置
USTRUCT(BlueprintType)
struct FAStarConfig
{
    GENERATED_BODY()

        // 启发式权重
        UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "AStar|Config")
        float HeuristicWeight;

    // 最大搜索节点数
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "AStar|Config")
        int32 MaxSearchNodes;

    // 搜索超时时间（秒）
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "AStar|Config")
        float SearchTimeout;

    // 是否允许对角线移动
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "AStar|Config")
        bool bAllowDiagonalMovement;

    // 对角线移动成本倍率
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "AStar|Config")
        float DiagonalCostMultiplier;

    // 层级切换成本
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "AStar|Config")
        float LayerSwitchCost;

    // 是否启用路径平滑
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "AStar|Config")
        bool bSmoothPath;

    // 平滑迭代次数
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "AStar|Config")
        int32 SmoothIterations;

    FAStarConfig()
        : HeuristicWeight(1.0f)
        , MaxSearchNodes(10000)
        , SearchTimeout(5.0f)
        , bAllowDiagonalMovement(true)
        , DiagonalCostMultiplier(1.414f)
        , LayerSwitchCost(10.0f)
        , bSmoothPath(true)
        , SmoothIterations(3)
    {}
};

// 寻路约束
USTRUCT(BlueprintType)
struct FPathfindingConstraints
{
    GENERATED_BODY()

        // 代理半径
        UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Constraints")
        float AgentRadius;

    // 代理高度
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Constraints")
        float AgentHeight;

    // 最大坡度角度
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Constraints")
        float MaxSlopeAngle;

    // 最大跳跃高度
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Constraints")
        float MaxJumpHeight;

    // 最大跳跃距离
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Constraints")
        float MaxJumpDistance;

    // 允许的寻路模式
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Constraints")
        TArray<EPathfindingMode> AllowedModes;

    // 是否允许飞行
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Constraints")
        bool bCanFly;

    // 是否允许游泳
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Constraints")
        bool bCanSwim;

    // 是否允许攀爬
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Constraints")
        bool bCanClimb;

    FPathfindingConstraints()
        : AgentRadius(50.0f)
        , AgentHeight(200.0f)
        , MaxSlopeAngle(45.0f)
        , MaxJumpHeight(200.0f)
        , MaxJumpDistance(500.0f)
        , bCanFly(false)
        , bCanSwim(true)
        , bCanClimb(false)
    {}
};

UCLASS()
class SIMULATION_API AAdvancedPathfindingSystem : public AActor
{
    GENERATED_BODY()

public:
    AAdvancedPathfindingSystem();

protected:
    virtual void BeginPlay() override;

public:
    virtual void Tick(float DeltaTime) override;

    // ==================== 核心组件 ====================

    // 导航系统引用
    UPROPERTY()
        UNavigationSystemV1* NavSystem;

    // RecastNavMesh引用
    UPROPERTY()
        ARecastNavMesh* NavMesh;

    // ==================== 八叉树数据 ====================

    // 八叉树节点池
    UPROPERTY()
        TArray<FOctreeNode> OctreeNodes;

    // 根节点索引
    UPROPERTY()
        int32 RootNodeIndex;

    // 八叉树边界
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Octree")
        FBox OctreeBounds;

    // 八叉树配置
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Octree")
        FOctreeConfig OctreeConfig;

    // 节点ID到数组索引的映射
    UPROPERTY()
        TMap<int32, int32> NodeIDToIndex;

    // ==================== 分层导航 ====================

    // 层级高度配置
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hierarchical|Layers")
        TMap<EPathfindingLayer, FVector2D> LayerHeightRanges;

    // 层级成本倍率
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hierarchical|Layers")
        TMap<EPathfindingLayer, float> LayerCostMultipliers;

    // 当前活跃的层级
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hierarchical|Layers")
        TArray<EPathfindingLayer> ActiveLayers;

    // ==================== A*配置 ====================

    // A*搜索配置
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "AStar")
        FAStarConfig AStarConfig;

    // 默认寻路约束
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "AStar")
        FPathfindingConstraints DefaultConstraints;

    // ==================== 性能与调试 ====================

    // 是否显示八叉树调试信息
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Debug")
        bool bShowOctreeDebug;

    // 是否显示路径调试信息
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Debug")
        bool bShowPathDebug;

    // 是否显示NavMesh连接
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Debug")
        bool bShowNavMeshConnections;

    // 调试显示层级
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Debug")
        EPathfindingLayer DebugLayer;

    // 调试显示持续时间
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Debug")
        float DebugDuration;

    // 是否启用性能统计
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Performance")
        bool bEnablePerformanceStats;

    // 是否启用路径缓存
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Performance")
        bool bEnablePathCaching;

    // 路径缓存大小
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Performance")
        int32 PathCacheSize;

    // ==================== 公共接口 ====================

    // 初始化系统
    UFUNCTION(BlueprintCallable, Category = "Pathfinding|Setup")
        void InitializeSystem(const FBox& WorldBounds);

    // 构建八叉树
    UFUNCTION(BlueprintCallable, Category = "Pathfinding|Octree")
        void BuildOctree();

    // 更新八叉树（动态障碍物）
    UFUNCTION(BlueprintCallable, Category = "Pathfinding|Octree")
        void UpdateOctreeRegion(const FBox& Region);

    // 查找路径（主要接口）
    UFUNCTION(BlueprintCallable, Category = "Pathfinding|Search")
        FHierarchicalPathResult FindPath(const FVector& StartLocation, const FVector& EndLocation,
            const FPathfindingConstraints& Constraints);

    // 分层A*搜索
    UFUNCTION(BlueprintCallable, Category = "Pathfinding|Search")
        FHierarchicalPathResult HierarchicalAStarSearch(const FVector& Start, const FVector& End,
            const FPathfindingConstraints& Constraints);

    // 获取位置所在的八叉树节点
    UFUNCTION(BlueprintPure, Category = "Pathfinding|Query")
        int32 GetOctreeNodeAtLocation(const FVector& Location) const;

    // 检查位置是否可通行
    UFUNCTION(BlueprintPure, Category = "Pathfinding|Query")
        bool IsLocationTraversable(const FVector& Location, const FPathfindingConstraints& Constraints) const;

    // 获取位置所属层级
    UFUNCTION(BlueprintPure, Category = "Pathfinding|Query")
        EPathfindingLayer GetLayerForLocation(const FVector& Location) const;

    // 投影到NavMesh
    UFUNCTION(BlueprintCallable, Category = "Pathfinding|NavMesh")
        bool ProjectToNavMesh(const FVector& Location, FVector& OutProjectedLocation, float SearchRadius = 500.0f);

    // 检查两点间是否有直线路径
    UFUNCTION(BlueprintPure, Category = "Pathfinding|Query")
        bool HasLineOfSight(const FVector& Start, const FVector& End, const FPathfindingConstraints& Constraints) const;

    // 平滑路径
    UFUNCTION(BlueprintCallable, Category = "Pathfinding|Optimization")
        void SmoothPath(TArray<FVector>& PathPoints, int32 Iterations = 3);

    // 简化路径
    UFUNCTION(BlueprintCallable, Category = "Pathfinding|Optimization")
        void SimplifyPath(TArray<FVector>& PathPoints, float Tolerance = 10.0f);

protected:
    // ==================== 八叉树构建 ====================

    // 递归构建八叉树节点
    int32 BuildOctreeNode(const FBox& Bounds, int32 Depth, int32 ParentIndex);

    // 检测节点状态
    EOctreeNodeState DetectNodeState(const FBox& Bounds);

    // 细分节点
    void SubdivideNode(int32 NodeIndex);

    // 连接到NavMesh
    void ConnectNodeToNavMesh(int32 NodeIndex);

    // 建立邻居关系
    void EstablishNeighborRelations();

    // 查找相邻节点
    void FindNeighbors(int32 NodeIndex);

    // ==================== A*搜索算法 ====================

    // 执行A*搜索
    bool ExecuteAStarSearch(const FVector& Start, const FVector& End,
        const FPathfindingConstraints& Constraints,
        TArray<FPathNode>& OutPath);

    // 计算启发式成本（欧几里得距离）
    float CalculateHeuristic(const FVector& From, const FVector& To) const;

    // 计算曼哈顿距离（用于网格化搜索）
    float CalculateManhattanDistance(const FVector& From, const FVector& To) const;

    // 获取节点的邻居
    void GetNodeNeighbors(int32 NodeIndex, TArray<int32>& OutNeighbors) const;

    // 重建路径
    void ReconstructPath(const TMap<int32, int32>& CameFrom, int32 CurrentNode,
        TArray<FPathNode>& OutPath) const;

    // ==================== 分层搜索策略 ====================

    // 高层抽象搜索
    bool HighLevelSearch(const FVector& Start, const FVector& End,
        TArray<int32>& OutAbstractPath);

    // 低层精细搜索
    bool LowLevelSearch(const TArray<int32>& AbstractPath,
        const FVector& Start, const FVector& End,
        TArray<FPathNode>& OutDetailedPath);

    // 层级切换代价计算
    float CalculateLayerSwitchCost(EPathfindingLayer From, EPathfindingLayer To) const;

    // 查找层级过渡点
    bool FindLayerTransition(const FVector& From, EPathfindingLayer FromLayer,
        const FVector& To, EPathfindingLayer ToLayer,
        FVector& OutTransitionPoint);

    // ==================== NavMesh集成 ====================

    // 从NavMesh查询路径
    bool QueryNavMeshPath(const FVector& Start, const FVector& End, TArray<FVector>& OutPath);

    // 检查NavMesh可达性
    bool IsReachableOnNavMesh(const FVector& Start, const FVector& End) const;

    // 获取NavMesh多边形
    bool GetNavMeshPolygonAtLocation(const FVector& Location, FNavPolyRef& OutPolyRef);

    // ==================== 工具函数 ====================

    // 体素化空间检测
    bool VoxelizeAndCheckObstacles(const FBox& Bounds, float& OutObstacleRatio);

    // 射线检测障碍物
    bool LineTraceObstacles(const FVector& Start, const FVector& End) const;

    // 球形检测障碍物
    bool SphereTraceObstacles(const FVector& Center, float Radius) const;

    // 计算路径长度
    float CalculatePathLength(const TArray<FVector>& PathPoints) const;

    // ==================== 调试可视化 ====================

    void DrawOctreeDebug();
    void DrawNodeDebug(const FOctreeNode& Node, FColor Color);
    void DrawPathDebug(const FHierarchicalPathResult& PathResult);
    void DrawNavMeshConnections();

private:
    // 节点计数器
    int32 NodeIDCounter;

    // 路径缓存
    TMap<uint64, FHierarchicalPathResult> PathCache;

    // 性能统计
    int32 TotalPathRequests;
    float AverageSearchTime;
    int32 AverageNodesSearched;

    // 生成缓存键
    uint64 GeneratePathCacheKey(const FVector& Start, const FVector& End) const;
};