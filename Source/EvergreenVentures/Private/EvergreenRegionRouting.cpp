#include "EvergreenRegionManager.h"

TArray<FVector> AEvergreenRegionManager::FindRoadRoute(const FVector& Start,const FVector& Finish) const
{
 struct FEdge{int32 To;double Cost;};
 TArray<FVector> Nodes;TArray<TArray<FEdge>> Edges;
 auto Node=[&](const FVector& P){for(int32 I=0;I<Nodes.Num();++I)if(FVector::DistSquared(Nodes[I],P)<1)return I;Edges.AddDefaulted();return Nodes.Add(P);};
 auto Link=[&](int32 A,int32 B){const double D=FVector::Dist(Nodes[A],Nodes[B]);Edges[A].Add({B,D});Edges[B].Add({A,D});};
 struct FSegment{int32 A,B;};TArray<FSegment> Segments;
 for(const auto& Road:Roads)for(int32 I=1;I<Road.Points.Num();++I)
 {const int32 A=Node(Road.Points[I-1]),B=Node(Road.Points[I]);Link(A,B);Segments.Add({A,B});}
 if(Segments.IsEmpty())return {};
 auto Closest=[&](const FVector& P,FVector& Out){double Best=UE_BIG_NUMBER;int32 Index=INDEX_NONE;for(int32 I=0;I<Segments.Num();++I){const auto& E=Segments[I];const FVector Q=FMath::ClosestPointOnSegment(P,Nodes[E.A],Nodes[E.B]);const double D=FVector::DistSquared(P,Q);if(D<Best){Best=D;Index=I;Out=Q;}}return Index;};
 FVector A,B;const int32 AS=Closest(Start,A),BS=Closest(Finish,B);const int32 Source=Node(A),Target=Node(B);
 for(const auto Pair:TArray<TPair<int32,int32>>{{Source,AS},{Target,BS}}){const auto E=Segments[Pair.Value];if(Pair.Key!=E.A)Link(Pair.Key,E.A);if(Pair.Key!=E.B)Link(Pair.Key,E.B);}
 if(AS==BS && Source!=Target)Link(Source,Target);
 TArray<double> Distance;Distance.Init(UE_BIG_NUMBER,Nodes.Num());TArray<int32> Parent;Parent.Init(INDEX_NONE,Nodes.Num());TArray<bool> Done;Done.Init(false,Nodes.Num());Distance[Source]=0;
 for(int32 K=0;K<Nodes.Num();++K)
 {
  int32 U=INDEX_NONE;double Best=UE_BIG_NUMBER;for(int32 I=0;I<Nodes.Num();++I)if(!Done[I] && Distance[I]<Best){Best=Distance[I];U=I;}
  if(U==INDEX_NONE || U==Target)break;Done[U]=true;
  for(const auto& E:Edges[U])if(Distance[U]+E.Cost<Distance[E.To]){Distance[E.To]=Distance[U]+E.Cost;Parent[E.To]=U;}
 }
 if(Distance[Target]>=UE_BIG_NUMBER)return {};
 TArray<FVector> Result;for(int32 At=Target;At!=INDEX_NONE;At=Parent[At]){Result.Insert(Nodes[At],0);if(At==Source)break;}
 if(FVector::Dist(Start,Result[0])>5)Result.Insert(Start,0);
 if(FVector::Dist(Finish,Result.Last())>5)Result.Add(Finish);return Result;
}
