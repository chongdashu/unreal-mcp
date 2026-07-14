#pragma once

#include "CoreMinimal.h"
#include "Json.h"

// Forward declarations
class AActor;
class UBlueprint;
class UEdGraph;
class UEdGraphNode;
class UEdGraphPin;
class UK2Node_Event;
class UK2Node_CallFunction;
class UK2Node_VariableGet;
class UK2Node_VariableSet;
class UK2Node_InputAction;
class UK2Node_Self;
class UFunction;

/**
 * Common utilities for UnrealMCP commands
 */
class UNREALMCP_API FUnrealMCPCommonUtils
{
public:
    // JSON utilities
    static TSharedPtr<FJsonObject> CreateErrorResponse(const FString& Message);
    static TSharedPtr<FJsonObject> CreateSuccessResponse(const TSharedPtr<FJsonObject>& Data = nullptr);
    static void GetIntArrayFromJson(const TSharedPtr<FJsonObject>& JsonObject, const FString& FieldName, TArray<int32>& OutArray);
    static void GetFloatArrayFromJson(const TSharedPtr<FJsonObject>& JsonObject, const FString& FieldName, TArray<float>& OutArray);
    static FVector2D GetVector2DFromJson(const TSharedPtr<FJsonObject>& JsonObject, const FString& FieldName);
    static FVector GetVectorFromJson(const TSharedPtr<FJsonObject>& JsonObject, const FString& FieldName);
    static FRotator GetRotatorFromJson(const TSharedPtr<FJsonObject>& JsonObject, const FString& FieldName);
    
    // Actor utilities
    static TSharedPtr<FJsonValue> ActorToJson(AActor* Actor);
    static TSharedPtr<FJsonObject> ActorToJsonObject(AActor* Actor, bool bDetailed = false);
    
    // Blueprint utilities
    static UBlueprint* FindBlueprint(const FString& BlueprintName);
    static UBlueprint* FindBlueprintByName(const FString& BlueprintName);
    static UEdGraph* FindOrCreateEventGraph(UBlueprint* Blueprint);

    // Genel sinif cozumleme — resolves native classes and blueprint generated classes alike
    // Accepts: bare names (Actor, PointLight), prefixed names (AActor, UStaticMeshComponent),
    // script paths (/Script/Engine.Actor) and content paths (/Game/BP_Foo or /Game/BP_Foo.BP_Foo_C)
    static UClass* FindClassByName(const FString& ClassName);

    // Resolve a graph inside any blueprint type: "" or "EventGraph" -> event graph,
    // otherwise searched in ubergraphs, functions, macros and delegate signatures
    static UEdGraph* FindGraphByName(UBlueprint* Blueprint, const FString& GraphName);

    // Find a node in any of the blueprint's graphs by its GUID string. Optionally
    // restrict to a named graph. OutGraph receives the graph that owns the node.
    static UEdGraphNode* FindNodeByGuid(UBlueprint* Blueprint, const FString& NodeGuid, const FString& GraphName, UEdGraph** OutGraph = nullptr);

    // Parse a user-facing type string ("Boolean", "Vector", "Array<Float>", "MyStruct",
    // "Object:/Script/Engine.Actor", "Class:Actor", any class/struct name) into a pin type
    static bool ParsePinType(const FString& TypeString, FEdGraphPinType& OutPinType, FString& OutError);

    // Ters yonde — human readable description of a pin type
    static FString PinTypeToString(const FEdGraphPinType& PinType);

    // Serialize graph structure for MCP clients
    static TSharedPtr<FJsonObject> PinToJson(UEdGraphPin* Pin);
    static TSharedPtr<FJsonObject> NodeToJson(UEdGraphNode* Node, bool bIncludePins = true);
    static TSharedPtr<FJsonObject> GraphToJson(UEdGraph* Graph, bool bIncludeNodes = true);

    // Set a pin's default from a JSON value (handles literals, vectors/rotators, object/class refs)
    static bool SetPinDefault(UEdGraphPin* Pin, const TSharedPtr<FJsonValue>& Value, FString& OutError);
    
    // Blueprint node utilities
    static UK2Node_Event* CreateEventNode(UEdGraph* Graph, const FString& EventName, const FVector2D& Position);
    static UK2Node_CallFunction* CreateFunctionCallNode(UEdGraph* Graph, UFunction* Function, const FVector2D& Position);
    static UK2Node_VariableGet* CreateVariableGetNode(UEdGraph* Graph, UBlueprint* Blueprint, const FString& VariableName, const FVector2D& Position);
    static UK2Node_VariableSet* CreateVariableSetNode(UEdGraph* Graph, UBlueprint* Blueprint, const FString& VariableName, const FVector2D& Position);
    static UK2Node_InputAction* CreateInputActionNode(UEdGraph* Graph, const FString& ActionName, const FVector2D& Position);
    static UK2Node_Self* CreateSelfReferenceNode(UEdGraph* Graph, const FVector2D& Position);
    static bool ConnectGraphNodes(UEdGraph* Graph, UEdGraphNode* SourceNode, const FString& SourcePinName, 
                                UEdGraphNode* TargetNode, const FString& TargetPinName);
    static UEdGraphPin* FindPin(UEdGraphNode* Node, const FString& PinName, EEdGraphPinDirection Direction = EGPD_MAX);
    static UK2Node_Event* FindExistingEventNode(UEdGraph* Graph, const FString& EventName);

    // Property utilities
    static bool SetObjectProperty(UObject* Object, const FString& PropertyName, 
                                 const TSharedPtr<FJsonValue>& Value, FString& OutErrorMessage);
}; 