#include "AdvancedPathfindingSystem.h"
#include "NavigationSystem.h"
#include "NavMesh/RecastNavMesh.h"
#include "DrawDebugHelpers.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"
#include "CollisionQueryParams.h"

AAdvancedPathfindingSystem::AAdvancedPathfindingSystem()
{
    PrimaryActorTick.bCanEverTick = true;
    NodeIDCounter = 0;
    RootNodeIndex = -1;

  // 默认激活所有层级
    ActiveLayers.Add(EPathfindingLayer::Ground);
    ActiveLayers.Add(EPathfindingLayer::LowAir);
    ActiveLayers.Add(EPathfindingLayer::MidAir);
}

void AAdvancedPathfindingSystem::BeginPlay()
{
    Super::BeginPlay();

    // 获取导航系统
    NavSystem = FNavigationSystem::GetCurrent<UNavigationSystemV1>(GetWorld());

    if (NavSystem)
    {
        NavMesh = Cast<ARecastNavMesh>(NavSystem->GetDefaultNavDataInstance());
    }

    // 自动初始化
    InitializeSystem(OctreeBounds);
}

void AAdvancedPathfindingSystem::Tick(float DeltaTime)
{
    Super::Tick(DeltaTime);

    // 调试可视化
    if (bShowOctreeDebug)
    {
        DrawOctreeDebug();
    }

    if (bShowNavMeshConnections)
    {
        DrawNavMeshConnections();
    }

    // 性能统计显示
    if (bEnablePerformanceStats && TotalPathRequests > 0)
    {
        GEngine->AddOnScreenDebugMessage(-1, 0.0f, FColor::Green,
            FString::Printf(TEXT("Path Requests: %d | Avg Time: %.2fms | Avg Nodes: %d | Cache Size: %d"),
                TotalPathRequests, AverageSearchTime, AverageNodesSearched, PathCache.Num()));
    }
}


void AAdvancedPathfindingSystem::InitializeSystem(const FBox& WorldBounds)
{
    OctreeBounds = WorldBounds;

    UE_LOG(LogTemp, Log, TEXT("Initializing Advanced Pathfinding System..."));
    UE_LOG(LogTemp, Log, TEXT("World Bounds: Min=%s, Max=%s"),
        *WorldBounds.Min.ToString(), *WorldBounds.Max.ToString());

    // 清空现有数据
    OctreeNodes.Empty();
    NodeIDToIndex.Empty();
    NodeIDCounter = 0;

    // 构建八叉树
    BuildOctree();

    // 建立邻居关系
    EstablishNeighborRelations();

    UE_LOG(LogTemp, Log, TEXT("Octree built with %d nodes"), OctreeNodes.Num());
}

// ==================== 八叉树构建 ====================

void AAdvancedPathfindingSystem::BuildOctree()
{
    float StartTime = FPlatformTime::Seconds();

    // 构建根节点
    RootNodeIndex = BuildOctreeNode(OctreeBounds, 0, -1);

    float ElapsedTime = (FPlatformTime::Seconds() - StartTime) * 1000.0f;
    UE_LOG(LogTemp, Log, TEXT("Octree build completed in %.2fms"), ElapsedTime);
}

int32 AAdvancedPathfindingSystem::BuildOctreeNode(const FBox& Bounds, int32 Depth, int32 ParentIndex)
{
    // 检查是否超过最大深度或最小尺寸
    FVector Extent = Bounds.GetExtent();
    float MinExtent = FMath::Min3(Extent.X, Extent.Y, Extent.Z);

    if (Depth >= OctreeConfig.MaxDepth || MinExtent < OctreeConfig.MinNodeSize)
    {
        return -1;
    }

    // 创建新节点
    FOctreeNode NewNode;
    NewNode.Bounds = Bounds;
    NewNode.Center = Bounds.GetCenter();
    NewNode.HalfSize = MinExtent;
    NewNode.Depth = Depth;
    NewNode.ParentIndex = ParentIndex;
    NewNode.NodeID = NodeIDCounter++;
    NewNode.bIsLeaf = true;

    // 检测节点状态
    NewNode.State = DetectNodeState(Bounds);

    // 添加到节点池
    int32 NodeIndex = OctreeNodes.Add(NewNode);
    NodeIDToIndex.Add(NewNode.NodeID, NodeIndex);

    // 如果节点部分被阻挡且启用自适应细分，则进行细分
    if (OctreeConfig.bAdaptiveSubdivision &&
        NewNode.State == EOctreeNodeState::Partial &&
        Depth < OctreeConfig.MaxDepth)
    {
        SubdivideNode(NodeIndex);
    }

    // 连接到NavMesh
    if (NewNode.State != EOctreeNodeState::Blocked)
    {
        ConnectNodeToNavMesh(NodeIndex);
    }

    return NodeIndex;
}

EOctreeNodeState AAdvancedPathfindingSystem::DetectNodeState(const FBox& Bounds)
{
    // 体素化检测
    float ObstacleRatio = 0.0f;
    VoxelizeAndCheckObstacles(Bounds, ObstacleRatio);

    if (ObstacleRatio >= 0.95f)
    {
        return EOctreeNodeState::Blocked;
    }
    else if (ObstacleRatio <= 0.05f)
    {
        return EOctreeNodeState::Full;
    }
    else if (ObstacleRatio >= OctreeConfig.SubdivisionThreshold)
    {
        return EOctreeNodeState::Partial;
    }
    else
    {
        return EOctreeNodeState::Full;
    }
}

void AAdvancedPathfindingSystem::SubdivideNode(int32 NodeIndex)
{
    if (!OctreeNodes.IsValidIndex(NodeIndex))
        return;

    FOctreeNode& Node = OctreeNodes[NodeIndex];

    if (!Node.bIsLeaf)
        return; // 已经细分过

    Node.bIsLeaf = false;

    FVector Center = Node.Center;
    float QuarterSize = Node.HalfSize * 0.5f;

    // 8个子节点的偏移
    const FVector Offsets[8] = {
        FVector(-QuarterSize, -QuarterSize, -QuarterSize), // 0: 左下后
        FVector(QuarterSize, -QuarterSize, -QuarterSize), // 1: 右下后
        FVector(-QuarterSize,  QuarterSize, -QuarterSize), // 2: 左上后
        FVector(QuarterSize,  QuarterSize, -QuarterSize), // 3: 右上后
        FVector(-QuarterSize, -QuarterSize,  QuarterSize), // 4: 左下前
        FVector(QuarterSize, -QuarterSize,  QuarterSize), // 5: 右下前
        FVector(-QuarterSize,  QuarterSize,  QuarterSize), // 6: 左上前
        FVector(QuarterSize,  QuarterSize,  QuarterSize)  // 7: 右上前
    };

    for (int32 i = 0; i < 8; ++i)
    {
        FVector ChildCenter = Center + Offsets[i];
        FBox ChildBounds(ChildCenter - FVector(QuarterSize), ChildCenter + FVector(QuarterSize));

        int32 ChildIndex = BuildOctreeNode(ChildBounds, Node.Depth + 1, NodeIndex);
        Node.ChildIndices[i] = ChildIndex;
    }
}

void AAdvancedPathfindingSystem::ConnectNodeToNavMesh(int32 NodeIndex)
{
    if (!NavMesh || !OctreeNodes.IsValidIndex(NodeIndex))
        return;

    FOctreeNode& Node = OctreeNodes[NodeIndex];

    // 在节点底部采样点
    FVector SamplePoint = Node.Center;
    SamplePoint.Z = Node.Bounds.Min.Z;

    // 查询NavMesh多边形
    FNavLocation NavLoc;
    if (NavSystem->ProjectPointToNavigation(SamplePoint, NavLoc, FVector(Node.HalfSize, Node.HalfSize, 500.0f)))
    {
        // 获取NavMesh多边形引用
        FNavPolyRef PolyRef;
        if (GetNavMeshPolygonAtLocation(NavLoc.Location, PolyRef))
        {
            Node.ConnectedNavPolys.AddUnique(PolyRef);
        }
    }
}

void AAdvancedPathfindingSystem::EstablishNeighborRelations()
{
    UE_LOG(LogTemp, Log, TEXT("Establishing neighbor relations..."));

    for (int32 i = 0; i < OctreeNodes.Num(); ++i)
    {
        FindNeighbors(i);
    }
}

void AAdvancedPathfindingSystem::FindNeighbors(int32 NodeIndex)
{
    if (!OctreeNodes.IsValidIndex(NodeIndex))
        return;

    FOctreeNode& Node = OctreeNodes[NodeIndex];

    const FVector Directions[6] = {
        FVector(0, 0, 1),   // 上
        FVector(0, 0, -1),  // 下
        FVector(0, 1, 0),   // 前
        FVector(0, -1, 0),  // 后
        FVector(-1, 0, 0),  // 左
        FVector(1, 0, 0)    // 右
    };

    for (int32 Dir = 0; Dir < 6; ++Dir)
    {
        FVector SearchPoint = Node.Center + Directions[Dir] * Node.HalfSize * 2.0f;
        int32 NeighborIndex = GetOctreeNodeAtLocation(SearchPoint);

        if (NeighborIndex >= 0 && NeighborIndex != NodeIndex)
        {
            Node.NeighborIndices[Dir] = NeighborIndex;
        }
    }
}

bool AAdvancedPathfindingSystem::VoxelizeAndCheckObstacles(const FBox& Bounds, float& OutObstacleRatio)
{
    float VoxelSize = OctreeConfig.ObstacleDetectionResolution;
    FVector Extent = Bounds.GetExtent();

    int32 SamplesX = FMath::Max(1, FMath::CeilToInt(Extent.X * 2.0f / VoxelSize));
    int32 SamplesY = FMath::Max(1, FMath::CeilToInt(Extent.Y * 2.0f / VoxelSize));
    int32 SamplesZ = FMath::Max(1, FMath::CeilToInt(Extent.Z * 2.0f / VoxelSize));

    int32 TotalSamples = SamplesX * SamplesY * SamplesZ;
    int32 BlockedSamples = 0;

    FCollisionQueryParams QueryParams;
    QueryParams.bTraceComplex = false;

    for (int32 x = 0; x < SamplesX; ++x)
    {
        for (int32 y = 0; y < SamplesY; ++y)
        {
            for (int32 z = 0; z < SamplesZ; ++z)
            {
                FVector SamplePoint = Bounds.Min + FVector(
                    x * VoxelSize + VoxelSize * 0.5f,
                    y * VoxelSize + VoxelSize * 0.5f,
                    z * VoxelSize + VoxelSize * 0.5f
                );

                // 球形检测
                if (SphereTraceObstacles(SamplePoint, VoxelSize * 0.4f))
                {
                    BlockedSamples++;
                }
            }
        }
    }

    OutObstacleRatio = (float)BlockedSamples / (float)TotalSamples;
    return OutObstacleRatio > 0.0f;
}

bool AAdvancedPathfindingSystem::SphereTraceObstacles(const FVector& Center, float Radius) const
{
    FCollisionShape Sphere = FCollisionShape::MakeSphere(Radius);
    FCollisionQueryParams QueryParams;
    QueryParams.bTraceComplex = false;

    return GetWorld()->OverlapBlockingTestByChannel(
        Center,
        FQuat::Identity,
        ECC_WorldStatic,
        Sphere,
        QueryParams
    );
}


FHierarchicalPathResult AAdvancedPathfindingSystem::FindPath(const FVector& StartLocation, const FVector& EndLocation,
    const FPathfindingConstraints& Constraints)
{
    float StartTime = FPlatformTime::Seconds();
    TotalPathRequests++;

    FHierarchicalPathResult Result;

    // 检查路径缓存
    if (bEnablePathCaching)
    {
        uint64 CacheKey = GeneratePathCacheKey(StartLocation, EndLocation);
        if (PathCache.Contains(CacheKey))
        {
            Result = PathCache[CacheKey];
            Result.SearchTime = 0.0f; // 从缓存获取
            return Result;
        }
    }

    // 执行分层A*搜索
    Result = HierarchicalAStarSearch(StartLocation, EndLocation, Constraints);

    // 平滑路径
    if (Result.bPathFound && AStarConfig.bSmoothPath)
    {
        SmoothPath(Result.PathPoints, AStarConfig.SmoothIterations);
    }

    // 简化路径
    if (Result.bPathFound)
    {
        SimplifyPath(Result.PathPoints, 10.0f);
    }

    // 计算搜索时间
    Result.SearchTime = (FPlatformTime::Seconds() - StartTime) * 1000.0f;

    // 更新统计
    AverageSearchTime = (AverageSearchTime * (TotalPathRequests - 1) + Result.SearchTime) / TotalPathRequests;
    AverageNodesSearched = (AverageNodesSearched * (TotalPathRequests - 1) + Result.NodesSearched) / TotalPathRequests;

    // 添加到缓存
    if (bEnablePathCaching && Result.bPathFound)
    {
        uint64 CacheKey = GeneratePathCacheKey(StartLocation, EndLocation);
        if (PathCache.Num() >= PathCacheSize)
        {
            auto It = PathCache.CreateIterator();
            It.RemoveCurrent();
        }
        PathCache.Add(CacheKey, Result);
    }

    // 调试显示
    if (bShowPathDebug)
    {
        DrawPathDebug(Result);
    }

    return Result;
}

FHierarchicalPathResult AAdvancedPathfindingSystem::HierarchicalAStarSearch(const FVector& Start, const FVector& End,
    const FPathfindingConstraints& Constraints)
{
    FHierarchicalPathResult Result;

    // 判断起点和终点的层级
    EPathfindingLayer StartLayer = GetLayerForLocation(Start);
    EPathfindingLayer EndLayer = GetLayerForLocation(End);

    Result.UsedLayers.Add(StartLayer);
    if (StartLayer != EndLayer)
    {
        Result.UsedLayers.Add(EndLayer);
    }

    // 如果都在地面层且NavMesh可达，优先使用NavMesh
    if (StartLayer == EPathfindingLayer::Ground &&
        EndLayer == EPathfindingLayer::Ground &&
        !Constraints.bCanFly)
    {
        TArray<FVector> NavPath;
        if (QueryNavMeshPath(Start, End, NavPath))
        {
            Result.PathPoints = NavPath;
            Result.bPathFound = true;
            Result.PathLength = CalculatePathLength(NavPath);
            return Result;
        }
    }

    // 使用八叉树+NavMesh混合搜索
    TArray<FPathNode> DetailedPath;
    if (ExecuteAStarSearch(Start, End, Constraints, DetailedPath))
    {
        Result.bPathFound = true;
        Result.PathNodes = DetailedPath;

        // 提取路径点
        for (const FPathNode& Node : DetailedPath)
        {
            Result.PathPoints.Add(Node.Location);
        }

        Result.PathLength = CalculatePathLength(Result.PathPoints);
        Result.NodesSearched = DetailedPath.Num();

        // 计算总成本
        if (DetailedPath.Num() > 0)
        {
            Result.TotalCost = DetailedPath.Last().GCost;
        }
    }

    return Result;
}


bool AAdvancedPathfindingSystem::ExecuteAStarSearch(const FVector& Start, const FVector& End,
    const FPathfindingConstraints& Constraints,
    TArray<FPathNode>& OutPath)
{
    // 获取起点和终点的八叉树节点
    int32 StartNodeIdx = GetOctreeNodeAtLocation(Start);
    int32 EndNodeIdx = GetOctreeNodeAtLocation(End);

    if (StartNodeIdx < 0 || EndNodeIdx < 0)
    {
        UE_LOG(LogTemp, Warning, TEXT("Start or End location not in valid octree node"));
        return false;
    }

    // 初始化开放列表和关闭列表
    TArray<int32> OpenList;
    TSet<int32> ClosedSet;
    TMap<int32, float> GScores;
    TMap<int32, float> FScores;
    TMap<int32, int32> CameFrom;

    // 起点加入开放列表
    OpenList.Add(StartNodeIdx);
    GScores.Add(StartNodeIdx, 0.0f);
    FScores.Add(StartNodeIdx, CalculateHeuristic(Start, End));

    int32 NodesSearched = 0;
    float SearchStartTime = FPlatformTime::Seconds();

    while (OpenList.Num() > 0)
    {
        // 检查超时和节点数限制
        if (NodesSearched >= AStarConfig.MaxSearchNodes)
        {
            UE_LOG(LogTemp, Warning, TEXT("A* search exceeded max nodes limit"));
            return false;
        }

        float ElapsedTime = FPlatformTime::Seconds() - SearchStartTime;
        if (ElapsedTime > AStarConfig.SearchTimeout)
        {
            UE_LOG(LogTemp, Warning, TEXT("A* search timeout"));
            return false;
        }

        // 找到F值最小的节点
        int32 CurrentIdx = OpenList[0];
        float MinF = FScores[CurrentIdx];

        for (int32 i = 1; i < OpenList.Num(); ++i)
        {
            float F = FScores[OpenList[i]];
            if (F < MinF)
            {
                MinF = F;
                CurrentIdx = OpenList[i];
            }
        }

        // 到达目标
        if (CurrentIdx == EndNodeIdx)
        {
            ReconstructPath(CameFrom, CurrentIdx, OutPath);
            return true;
        }

        // 从开放列表移除，加入关闭列表
        OpenList.Remove(CurrentIdx);
        ClosedSet.Add(CurrentIdx);
        NodesSearched++;

        // 获取邻居节点
        TArray<int32> Neighbors;
        GetNodeNeighbors(CurrentIdx, Neighbors);

        for (int32 NeighborIdx : Neighbors)
        {
            if (ClosedSet.Contains(NeighborIdx))
                continue;

            if (!OctreeNodes.IsValidIndex(NeighborIdx))
                continue;

            const FOctreeNode& NeighborNode = OctreeNodes[NeighborIdx];

            // 检查节点是否可通行
            if (NeighborNode.State == EOctreeNodeState::Blocked)
                continue;

            // 计算新的G成本
            float TentativeG = GScores[CurrentIdx] +
                FVector::Dist(OctreeNodes[CurrentIdx].Center, NeighborNode.Center) *
                NeighborNode.TraversalCost;

            // 添加层级切换成本
            EPathfindingLayer CurrentLayer = GetLayerForLocation(OctreeNodes[CurrentIdx].Center);
            EPathfindingLayer NeighborLayer = GetLayerForLocation(NeighborNode.Center);
            if (CurrentLayer != NeighborLayer)
            {
                TentativeG += AStarConfig.LayerSwitchCost;
            }

            if (!GScores.Contains(NeighborIdx) || TentativeG < GScores[NeighborIdx])
            {
                CameFrom.Add(NeighborIdx, CurrentIdx);
                GScores.Add(NeighborIdx, TentativeG);

                float H = CalculateHeuristic(NeighborNode.Center, End) * AStarConfig.HeuristicWeight;
                FScores.Add(NeighborIdx, TentativeG + H);

                if (!OpenList.Contains(NeighborIdx))
                {
                    OpenList.Add(NeighborIdx);
                }
            }
        }
    }

    UE_LOG(LogTemp, Warning, TEXT("A* search failed to find path"));
    return false;
}

void AAdvancedPathfindingSystem::ReconstructPath(const TMap<int32, int32>& CameFrom, int32 CurrentNode,
    TArray<FPathNode>& OutPath) const
{
    TArray<int32> NodeIndices;
    int32 Current = CurrentNode;

    while (CameFrom.Contains(Current))
    {
        NodeIndices.Insert(Current, 0);
        Current = CameFrom[Current];
    }
    NodeIndices.Insert(Current, 0); // 添加起点

    // 转换为路径节点
    for (int32 NodeIdx : NodeIndices)
    {
        if (OctreeNodes.IsValidIndex(NodeIdx))
        {
            FPathNode PathNode;
            PathNode.Location = OctreeNodes[NodeIdx].Center;
            PathNode.OctreeNodeID = OctreeNodes[NodeIdx].NodeID;
            PathNode.Layer = GetLayerForLocation(PathNode.Location);
            PathNode.bOnNavMesh = OctreeNodes[NodeIdx].ConnectedNavPolys.Num() > 0;

            OutPath.Add(PathNode);
        }
    }
}

float AAdvancedPathfindingSystem::CalculateHeuristic(const FVector& From, const FVector& To) const
{
    // 欧几里得距离
    return FVector::Dist(From, To);
}

float AAdvancedPathfindingSystem::CalculateManhattanDistance(const FVector& From, const FVector& To) const
{
    return FMath::Abs(From.X - To.X) + FMath::Abs(From.Y - To.Y) + FMath::Abs(From.Z - To.Z);
}

void AAdvancedPathfindingSystem::GetNodeNeighbors(int32 NodeIndex, TArray<int32>& OutNeighbors) const
{
    if (!OctreeNodes.IsValidIndex(NodeIndex))
        return;

    const FOctreeNode& Node = OctreeNodes[NodeIndex];

    // 添加6个方向的邻居
    for (int32 NeighborIdx : Node.NeighborIndices)
    {
        if (NeighborIdx >= 0)
        {
            OutNeighbors.AddUnique(NeighborIdx);
        }
    }

    // 如果启用对角线移动，添加对角线邻居
    if (AStarConfig.bAllowDiagonalMovement)
    {
        // 简化版：检查周围节点
        float SearchRadius = Node.HalfSize * 2.5f;

        for (int32 i = 0; i < OctreeNodes.Num(); ++i)
        {
            if (i == NodeIndex || OutNeighbors.Contains(i))
                continue;

            float Dist = FVector::Dist(Node.Center, OctreeNodes[i].Center);
            if (Dist < SearchRadius && Dist > 0.1f)
            {
                OutNeighbors.Add(i);
            }
        }
    }
}

// ==================== NavMesh集成 ====================

bool AAdvancedPathfindingSystem::QueryNavMeshPath(const FVector& Start, const FVector& End, TArray<FVector>& OutPath)
{
    if (!NavSystem || !NavMesh)
        return false;

    FPathFindingQuery Query;
    Query.StartLocation = Start;
    Query.EndLocation = End;
    Query.NavData = NavMesh;

    FPathFindingResult Result = NavSystem->FindPathSync(Query);

    if (Result.IsSuccessful() && Result.Path.IsValid())
    {
        const TArray<FNavPathPoint>& Points = Result.Path->GetPathPoints();
        for (const FNavPathPoint& Point : Points)
        {
            OutPath.Add(Point.Location);
        }
        return true;
    }

    return false;
}

bool AAdvancedPathfindingSystem::ProjectToNavMesh(const FVector& Location, FVector& OutProjectedLocation, float SearchRadius)
{
    if (!NavSystem)
        return false;

    FNavLocation NavLoc;
    if (NavSystem->ProjectPointToNavigation(Location, NavLoc, FVector(SearchRadius, SearchRadius, SearchRadius)))
    {
        OutProjectedLocation = NavLoc.Location;
        return true;
    }

    return false;
}

bool AAdvancedPathfindingSystem::GetNavMeshPolygonAtLocation(const FVector& Location, FNavPolyRef& OutPolyRef)
{
    if (!NavMesh)
        return false;

    FNavLocation NavLoc;
    if (NavSystem->ProjectPointToNavigation(Location, NavLoc))
    {
        OutPolyRef = NavLoc.NodeRef;
        return true;
    }

    return false;
}

// ==================== 查询函数 ====================

int32 AAdvancedPathfindingSystem::GetOctreeNodeAtLocation(const FVector& Location) const
{
    // 从根节点开始递归搜索
    if (RootNodeIndex < 0 || !OctreeNodes.IsValidIndex(RootNodeIndex))
        return -1;

    // 广度优先搜索找到包含该点的最小节点
    TArray<int32> SearchQueue;
    SearchQueue.Add(RootNodeIndex);

    int32 BestMatch = -1;
    float BestSize = FLT_MAX;

    while (SearchQueue.Num() > 0)
    {
        int32 CurrentIdx = SearchQueue[0];
        SearchQueue.RemoveAt(0);

        if (!OctreeNodes.IsValidIndex(CurrentIdx))
            continue;

        const FOctreeNode& Node = OctreeNodes[CurrentIdx];

        // 检查点是否在节点内
        if (Node.Bounds.IsInside(Location))
        {
            if (Node.bIsLeaf)
            {
                // 叶子节点，检查是否是最佳匹配
                if (Node.HalfSize < BestSize)
                {
                    BestSize = Node.HalfSize;
                    BestMatch = CurrentIdx;
                }
            }
            else
            {
                // 非叶子节点，检查子节点
                for (int32 ChildIdx : Node.ChildIndices)
                {
                    if (ChildIdx >= 0)
                    {
                        SearchQueue.Add(ChildIdx);
                    }
                }
            }
        }
    }

    return BestMatch;
}

bool AAdvancedPathfindingSystem::IsLocationTraversable(const FVector& Location, const FPathfindingConstraints& Constraints) const
{
    int32 NodeIdx = GetOctreeNodeAtLocation(Location);

    if (NodeIdx < 0)
        return false;

    const FOctreeNode& Node = OctreeNodes[NodeIdx];

    // 检查节点状态
    if (Node.State == EOctreeNodeState::Blocked)
        return false;

    // 检查是否有足够空间
    if (Constraints.AgentRadius > Node.HalfSize)
        return false;

    // 球形碰撞检测
    return !SphereTraceObstacles(Location, Constraints.AgentRadius);
}

EPathfindingLayer AAdvancedPathfindingSystem::GetLayerForLocation(const FVector& Location) const
{
    float Height = Location.Z;

    for (const auto& Pair : LayerHeightRanges)
    {
        if (Height >= Pair.Value.X && Height <= Pair.Value.Y)
        {
            return Pair.Key;
        }
    }

    return EPathfindingLayer::Ground;
}

bool AAdvancedPathfindingSystem::HasLineOfSight(const FVector& Start, const FVector& End, const FPathfindingConstraints& Constraints) const
{
    // 射线检测
    if (LineTraceObstacles(Start, End))
        return false;

    // 球形扫描检测
    FVector Direction = (End - Start).GetSafeNormal();
    float Distance = FVector::Dist(Start, End);
    int32 Steps = FMath::CeilToInt(Distance / Constraints.AgentRadius);

    for (int32 i = 0; i <= Steps; ++i)
    {
        float Alpha = (float)i / (float)Steps;
        FVector TestPoint = FMath::Lerp(Start, End, Alpha);

        if (SphereTraceObstacles(TestPoint, Constraints.AgentRadius))
            return false;
    }

    return true;
}

bool AAdvancedPathfindingSystem::LineTraceObstacles(const FVector& Start, const FVector& End) const
{
    FHitResult Hit;
    FCollisionQueryParams QueryParams;
    QueryParams.bTraceComplex = false;

    return GetWorld()->LineTraceSingleByChannel(
        Hit,
        Start,
        End,
        ECC_WorldStatic,
        QueryParams
    );
}

// ==================== 路径优化 ====================

void AAdvancedPathfindingSystem::SmoothPath(TArray<FVector>& PathPoints, int32 Iterations)
{
    if (PathPoints.Num() < 3)
        return;

    for (int32 Iter = 0; Iter < Iterations; ++Iter)
    {
        TArray<FVector> SmoothedPath;
        SmoothedPath.Add(PathPoints[0]); // 保留起点

        for (int32 i = 1; i < PathPoints.Num() - 1; ++i)
        {
            // 简单的移动平均平滑
            FVector Smoothed = (PathPoints[i - 1] + PathPoints[i] + PathPoints[i + 1]) / 3.0f;

            // 检查平滑后的点是否仍然可通行
            if (!LineTraceObstacles(SmoothedPath.Last(), Smoothed))
            {
                SmoothedPath.Add(Smoothed);
            }
            else
            {
                SmoothedPath.Add(PathPoints[i]);
            }
        }

        SmoothedPath.Add(PathPoints.Last()); // 保留终点
        PathPoints = SmoothedPath;
    }
}

void AAdvancedPathfindingSystem::SimplifyPath(TArray<FVector>& PathPoints, float Tolerance)
{
    if (PathPoints.Num() < 3)
        return;

    TArray<FVector> SimplifiedPath;
    SimplifiedPath.Add(PathPoints[0]);

    int32 CurrentIdx = 0;

    while (CurrentIdx < PathPoints.Num() - 1)
    {
        int32 FarthestIdx = CurrentIdx + 1;

        // 尝试跳过尽可能多的点
        for (int32 i = CurrentIdx + 2; i < PathPoints.Num(); ++i)
        {
            if (HasLineOfSight(PathPoints[CurrentIdx], PathPoints[i], DefaultConstraints))
            {
                FarthestIdx = i;
            }
            else
            {
                break;
            }
        }

        SimplifiedPath.Add(PathPoints[FarthestIdx]);
        CurrentIdx = FarthestIdx;
    }

    PathPoints = SimplifiedPath;
}

float AAdvancedPathfindingSystem::CalculatePathLength(const TArray<FVector>& PathPoints) const
{
    float TotalLength = 0.0f;

    for (int32 i = 0; i < PathPoints.Num() - 1; ++i)
    {
        TotalLength += FVector::Dist(PathPoints[i], PathPoints[i + 1]);
    }

    return TotalLength;
}

// ==================== 动态更新 ====================

void AAdvancedPathfindingSystem::UpdateOctreeRegion(const FBox& Region)
{
    // 查找受影响的节点
    TArray<int32> AffectedNodes;

    for (int32 i = 0; i < OctreeNodes.Num(); ++i)
    {
        if (OctreeNodes[i].Bounds.Intersect(Region))
        {
            AffectedNodes.Add(i);
        }
    }

    // 重新评估这些节点的状态
    for (int32 NodeIdx : AffectedNodes)
    {
        FOctreeNode& Node = OctreeNodes[NodeIdx];
        EOctreeNodeState NewState = DetectNodeState(Node.Bounds);

        if (NewState != Node.State)
        {
            Node.State = NewState;

            // 如果状态改变，可能需要重新细分或合并
            if (NewState == EOctreeNodeState::Partial && Node.bIsLeaf)
            {
                SubdivideNode(NodeIdx);
            }
        }
    }

    // 清除受影响区域的路径缓存
    TArray<uint64> KeysToRemove;
    for (const auto& Pair : PathCache)
    {
        // 简化检查：清除所有缓存
        KeysToRemove.Add(Pair.Key);
    }

    for (uint64 Key : KeysToRemove)
    {
        PathCache.Remove(Key);
    }

    UE_LOG(LogTemp, Log, TEXT("Updated %d octree nodes, cleared %d cached paths"),
        AffectedNodes.Num(), KeysToRemove.Num());
}

// ==================== 工具函数 ====================

uint64 AAdvancedPathfindingSystem::GeneratePathCacheKey(const FVector& Start, const FVector& End) const
{
    // 简单的哈希函数
    uint32 StartHash = GetTypeHash(FIntVector(Start.X, Start.Y, Start.Z));
    uint32 EndHash = GetTypeHash(FIntVector(End.X, End.Y, End.Z));

    return ((uint64)StartHash << 32) | EndHash;
}


void AAdvancedPathfindingSystem::DrawOctreeDebug()
{
    for (const FOctreeNode& Node : OctreeNodes)
    {
        // 只绘制特定层级或深度的节点
        EPathfindingLayer NodeLayer = GetLayerForLocation(Node.Center);

        if (DebugLayer != NodeLayer)
            continue;

        FColor DebugColor;
        switch (Node.State)
        {
        case EOctreeNodeState::Empty:
            DebugColor = FColor::White;
            break;
        case EOctreeNodeState::Partial:
            DebugColor = FColor::Yellow;
            break;
        case EOctreeNodeState::Full:
            DebugColor = FColor::Green;
            break;
        case EOctreeNodeState::Blocked:
            DebugColor = FColor::Red;
            break;
        default:
            DebugColor = FColor::White;
        }

        DrawNodeDebug(Node, DebugColor);
    }
}

void AAdvancedPathfindingSystem::DrawNodeDebug(const FOctreeNode& Node, FColor Color)
{
    // 绘制边界框
    DrawDebugBox(
        GetWorld(),
        Node.Center,
        Node.Bounds.GetExtent(),
        Color,
        false,
        DebugDuration,
        0,
        Node.bIsLeaf ? 2.0f : 1.0f
    );

    // 绘制节点ID
    DrawDebugString(
        GetWorld(),
        Node.Center,
        FString::Printf(TEXT("ID:%d D:%d"), Node.NodeID, Node.Depth),
        nullptr,
        FColor::White,
        DebugDuration,
        false
    );

    // 绘制邻居连接
    for (int32 NeighborIdx : Node.NeighborIndices)
    {
        if (NeighborIdx >= 0 && OctreeNodes.IsValidIndex(NeighborIdx))
        {
            DrawDebugLine(
                GetWorld(),
                Node.Center,
                OctreeNodes[NeighborIdx].Center,
                FColor::Cyan,
                false,
                DebugDuration,
                0,
                1.0f
            );
        }
    }
}

void AAdvancedPathfindingSystem::DrawPathDebug(const FHierarchicalPathResult& PathResult)
{
    if (!PathResult.bPathFound || PathResult.PathPoints.Num() < 2)
        return;

    // 绘制路径线
    for (int32 i = 0; i < PathResult.PathPoints.Num() - 1; ++i)
    {
        FColor LineColor = FColor::Green;

        // 根据层级改变颜色
        if (i < PathResult.PathNodes.Num())
        {
            switch (PathResult.PathNodes[i].Layer)
            {
            case EPathfindingLayer::Ground:
                LineColor = FColor::Green;
                break;
            case EPathfindingLayer::LowAir:
                LineColor = FColor::Cyan;
                break;
            case EPathfindingLayer::MidAir:
                LineColor = FColor::Blue;
                break;
            case EPathfindingLayer::HighAir:
                LineColor = FColor::Purple;
                break;
            case EPathfindingLayer::Underground:
                LineColor = FColor::Orange;
                break;
            }
        }

        DrawDebugLine(
            GetWorld(),
            PathResult.PathPoints[i],
            PathResult.PathPoints[i + 1],
            LineColor,
            false,
            DebugDuration,
            0,
            5.0f
        );

        // 绘制路径点
        DrawDebugSphere(
            GetWorld(),
            PathResult.PathPoints[i],
            20.0f,
            12,
            LineColor,
            false,
            DebugDuration
        );
    }

    // 绘制终点
    DrawDebugSphere(
        GetWorld(),
        PathResult.PathPoints.Last(),
        30.0f,
        12,
        FColor::Red,
        false,
        DebugDuration
    );

    // 显示路径信息
    FVector MidPoint = PathResult.PathPoints[PathResult.PathPoints.Num() / 2];
    DrawDebugString(
        GetWorld(),
        MidPoint + FVector(0, 0, 100),
        FString::Printf(TEXT("Length: %.1f | Cost: %.1f | Time: %.2fms | Nodes: %d"),
            PathResult.PathLength,
            PathResult.TotalCost,
            PathResult.SearchTime,
            PathResult.NodesSearched),
        nullptr,
        FColor::Yellow,
        DebugDuration,
        true
    );
}

void AAdvancedPathfindingSystem::DrawNavMeshConnections()
{
    for (const FOctreeNode& Node : OctreeNodes)
    {
        if (Node.ConnectedNavPolys.Num() > 0)
        {
            // 绘制与NavMesh的连接
            DrawDebugSphere(
                GetWorld(),
                Node.Center,
                15.0f,
                8,
                FColor::Magenta,
                false,
                DebugDuration
            );

            // 投影到NavMesh并绘制连接线
            FVector ProjectedLoc;
            if (ProjectToNavMesh(Node.Center, ProjectedLoc))
            {
                DrawDebugLine(
                    GetWorld(),
                    Node.Center,
                    ProjectedLoc,
                    FColor::Magenta,
                    false,
                    DebugDuration,
                    0,
                    2.0f
                );
            }
        }
    }
}