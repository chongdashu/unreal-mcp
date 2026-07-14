#include "Commands/UnrealMCPCommonUtils.h"
#include "GameFramework/Actor.h"
#include "Engine/Blueprint.h"
#include "EdGraph/EdGraph.h"
#include "EdGraph/EdGraphNode.h"
#include "EdGraph/EdGraphPin.h"
#include "K2Node_Event.h"
#include "K2Node_CallFunction.h"
#include "K2Node_VariableGet.h"
#include "K2Node_VariableSet.h"
#include "K2Node_InputAction.h"
#include "K2Node_Self.h"
#include "EdGraphSchema_K2.h"
#include "Kismet2/BlueprintEditorUtils.h"
#include "Components/StaticMeshComponent.h"
#include "Components/LightComponent.h"
#include "Components/PrimitiveComponent.h"
#include "Components/SceneComponent.h"
#include "UObject/UObjectIterator.h"
#include "Engine/Selection.h"
#include "EditorAssetLibrary.h"
#include "AssetRegistry/AssetRegistryModule.h"
#include "Engine/BlueprintGeneratedClass.h"
#include "BlueprintNodeSpawner.h"
#include "BlueprintActionDatabase.h"
#include "Dom/JsonObject.h"
#include "Dom/JsonValue.h"
#include "Engine/LevelScriptBlueprint.h"
#include "Editor.h"
#include "UObject/UnrealType.h"
#include "Engine/UserDefinedStruct.h"

// JSON Utilities
TSharedPtr<FJsonObject> FUnrealMCPCommonUtils::CreateErrorResponse(const FString& Message)
{
    TSharedPtr<FJsonObject> ResponseObject = MakeShared<FJsonObject>();
    ResponseObject->SetBoolField(TEXT("success"), false);
    ResponseObject->SetStringField(TEXT("error"), Message);
    return ResponseObject;
}

TSharedPtr<FJsonObject> FUnrealMCPCommonUtils::CreateSuccessResponse(const TSharedPtr<FJsonObject>& Data)
{
    TSharedPtr<FJsonObject> ResponseObject = MakeShared<FJsonObject>();
    ResponseObject->SetBoolField(TEXT("success"), true);
    
    if (Data.IsValid())
    {
        ResponseObject->SetObjectField(TEXT("data"), Data);
    }
    
    return ResponseObject;
}

void FUnrealMCPCommonUtils::GetIntArrayFromJson(const TSharedPtr<FJsonObject>& JsonObject, const FString& FieldName, TArray<int32>& OutArray)
{
    OutArray.Reset();
    
    if (!JsonObject->HasField(FieldName))
    {
        return;
    }
    
    const TArray<TSharedPtr<FJsonValue>>* JsonArray;
    if (JsonObject->TryGetArrayField(FieldName, JsonArray))
    {
        for (const TSharedPtr<FJsonValue>& Value : *JsonArray)
        {
            OutArray.Add((int32)Value->AsNumber());
        }
    }
}

void FUnrealMCPCommonUtils::GetFloatArrayFromJson(const TSharedPtr<FJsonObject>& JsonObject, const FString& FieldName, TArray<float>& OutArray)
{
    OutArray.Reset();
    
    if (!JsonObject->HasField(FieldName))
    {
        return;
    }
    
    const TArray<TSharedPtr<FJsonValue>>* JsonArray;
    if (JsonObject->TryGetArrayField(FieldName, JsonArray))
    {
        for (const TSharedPtr<FJsonValue>& Value : *JsonArray)
        {
            OutArray.Add((float)Value->AsNumber());
        }
    }
}

FVector2D FUnrealMCPCommonUtils::GetVector2DFromJson(const TSharedPtr<FJsonObject>& JsonObject, const FString& FieldName)
{
    FVector2D Result(0.0f, 0.0f);
    
    if (!JsonObject->HasField(FieldName))
    {
        return Result;
    }
    
    const TArray<TSharedPtr<FJsonValue>>* JsonArray;
    if (JsonObject->TryGetArrayField(FieldName, JsonArray) && JsonArray->Num() >= 2)
    {
        Result.X = (float)(*JsonArray)[0]->AsNumber();
        Result.Y = (float)(*JsonArray)[1]->AsNumber();
    }
    
    return Result;
}

FVector FUnrealMCPCommonUtils::GetVectorFromJson(const TSharedPtr<FJsonObject>& JsonObject, const FString& FieldName)
{
    FVector Result(0.0f, 0.0f, 0.0f);
    
    if (!JsonObject->HasField(FieldName))
    {
        return Result;
    }
    
    const TArray<TSharedPtr<FJsonValue>>* JsonArray;
    if (JsonObject->TryGetArrayField(FieldName, JsonArray) && JsonArray->Num() >= 3)
    {
        Result.X = (float)(*JsonArray)[0]->AsNumber();
        Result.Y = (float)(*JsonArray)[1]->AsNumber();
        Result.Z = (float)(*JsonArray)[2]->AsNumber();
    }
    
    return Result;
}

FRotator FUnrealMCPCommonUtils::GetRotatorFromJson(const TSharedPtr<FJsonObject>& JsonObject, const FString& FieldName)
{
    FRotator Result(0.0f, 0.0f, 0.0f);
    
    if (!JsonObject->HasField(FieldName))
    {
        return Result;
    }
    
    const TArray<TSharedPtr<FJsonValue>>* JsonArray;
    if (JsonObject->TryGetArrayField(FieldName, JsonArray) && JsonArray->Num() >= 3)
    {
        Result.Pitch = (float)(*JsonArray)[0]->AsNumber();
        Result.Yaw = (float)(*JsonArray)[1]->AsNumber();
        Result.Roll = (float)(*JsonArray)[2]->AsNumber();
    }
    
    return Result;
}

// Blueprint Utilities
UBlueprint* FUnrealMCPCommonUtils::FindBlueprint(const FString& BlueprintName)
{
    return FindBlueprintByName(BlueprintName);
}

UBlueprint* FUnrealMCPCommonUtils::FindBlueprintByName(const FString& BlueprintName)
{
    if (BlueprintName.Equals(TEXT("LevelBlueprint"), ESearchCase::IgnoreCase) ||
        BlueprintName.EndsWith(TEXT("_LevelBlueprint"), ESearchCase::IgnoreCase))
    {
        // Try GEditor world first
        if (GEditor)
        {
            UWorld* World = GEditor->GetEditorWorldContext().World();
            if (World && World->PersistentLevel)
            {
                ULevelScriptBlueprint* LevelBP = World->PersistentLevel->GetLevelScriptBlueprint(false);
                if (LevelBP)
                {
                    return LevelBP;
                }
            }
        }
        // Fallback: GWorld
        if (GWorld && GWorld->PersistentLevel)
        {
            ULevelScriptBlueprint* LevelBP = GWorld->PersistentLevel->GetLevelScriptBlueprint(false);
            if (LevelBP)
            {
                return LevelBP;
            }
        }
        // Last resort: iterate all loaded level script blueprints
        for (TObjectIterator<ULevelScriptBlueprint> It; It; ++It)
        {
            if (IsValid(*It))
            {
                return *It;
            }
        }
    }

    // If caller passed a full content path, use it directly.
    if (BlueprintName.StartsWith(TEXT("/")))
    {
        if (UBlueprint* BP = LoadObject<UBlueprint>(nullptr, *BlueprintName))
        {
            return BP;
        }
    }

    // Search the asset registry for any Blueprint whose short asset name matches.
    FAssetRegistryModule& AR = FModuleManager::LoadModuleChecked<FAssetRegistryModule>(TEXT("AssetRegistry"));
    TArray<FAssetData> Assets;
    FARFilter Filter;
    Filter.ClassPaths.Add(UBlueprint::StaticClass()->GetClassPathName());
    Filter.bRecursiveClasses = true;
    AR.Get().GetAssets(Filter, Assets);
    for (const FAssetData& Asset : Assets)
    {
        if (Asset.AssetName.ToString().Equals(BlueprintName, ESearchCase::IgnoreCase))
        {
            return Cast<UBlueprint>(Asset.GetAsset());
        }
    }

    // Legacy fallback: try the old hardcoded path.
    FString AssetPath = TEXT("/Game/Blueprints/") + BlueprintName;
    return LoadObject<UBlueprint>(nullptr, *AssetPath);
}

UClass* FUnrealMCPCommonUtils::FindClassByName(const FString& ClassName)
{
    if (ClassName.IsEmpty())
    {
        return nullptr;
    }

    FString Name = ClassName;
    Name.TrimStartAndEndInline();

    // Tam yol verildiyse — script or content path
    if (Name.StartsWith(TEXT("/")))
    {
        if (UClass* Loaded = LoadObject<UClass>(nullptr, *Name))
        {
            return Loaded;
        }
        // Content path to a blueprint asset: append _C or load the blueprint itself
        if (UBlueprint* BP = LoadObject<UBlueprint>(nullptr, *Name))
        {
            return BP->GeneratedClass;
        }
        FString WithSuffix = Name + TEXT("_C");
        if (UClass* Loaded = LoadObject<UClass>(nullptr, *WithSuffix))
        {
            return Loaded;
        }
        return nullptr;
    }

    // Name may carry a blueprint class suffix already
    FString BareName = Name;
    BareName.RemoveFromEnd(TEXT("_C"));

    // Direct lookup, then with standard prefixes
    TArray<FString> Candidates;
    Candidates.Add(Name);
    if (!Name.StartsWith(TEXT("U"))) { Candidates.Add(TEXT("U") + Name); }
    if (!Name.StartsWith(TEXT("A"))) { Candidates.Add(TEXT("A") + Name); }

    for (const FString& Candidate : Candidates)
    {
        if (UClass* Found = FindFirstObject<UClass>(*Candidate, EFindFirstObjectOptions::None))
        {
            return Found;
        }
    }

    // Try well known script packages (covers classes not yet loaded)
    static const TCHAR* ScriptPackages[] = {
        TEXT("/Script/Engine"), TEXT("/Script/CoreUObject"), TEXT("/Script/UMG"),
        TEXT("/Script/AIModule"), TEXT("/Script/EnhancedInput"), TEXT("/Script/InputCore"),
        TEXT("/Script/GameplayTasks"), TEXT("/Script/NavigationSystem"), TEXT("/Script/PhysicsCore")
    };
    for (const TCHAR* Package : ScriptPackages)
    {
        for (const FString& Candidate : { Name, BareName })
        {
            FString StrippedCandidate = Candidate;
            // Script paths use the reflected name without the C++ prefix
            if (StrippedCandidate.Len() > 1 && (StrippedCandidate[0] == TEXT('U') || StrippedCandidate[0] == TEXT('A')) && FChar::IsUpper(StrippedCandidate[1]))
            {
                // keep as-is too; try both stripped and unstripped below
            }
            FString Path = FString::Printf(TEXT("%s.%s"), Package, *StrippedCandidate);
            if (UClass* Loaded = LoadObject<UClass>(nullptr, *Path))
            {
                return Loaded;
            }
        }
    }

    // Prefixed names: /Script paths never carry U/A prefixes, retry stripped
    if (Name.Len() > 1 && (Name[0] == TEXT('U') || Name[0] == TEXT('A')) && FChar::IsUpper(Name[1]))
    {
        FString Stripped = Name.Mid(1);
        for (const TCHAR* Package : ScriptPackages)
        {
            FString Path = FString::Printf(TEXT("%s.%s"), Package, *Stripped);
            if (UClass* Loaded = LoadObject<UClass>(nullptr, *Path))
            {
                return Loaded;
            }
        }
    }

    // Son care: blueprint asset adi olabilir — resolve through the asset registry
    if (UBlueprint* BP = FindBlueprintByName(BareName))
    {
        return BP->GeneratedClass;
    }

    return nullptr;
}

UEdGraph* FUnrealMCPCommonUtils::FindGraphByName(UBlueprint* Blueprint, const FString& GraphName)
{
    if (!Blueprint)
    {
        return nullptr;
    }

    if (GraphName.IsEmpty() || GraphName.Equals(TEXT("EventGraph"), ESearchCase::IgnoreCase))
    {
        return FindOrCreateEventGraph(Blueprint);
    }

    TArray<UEdGraph*> AllGraphs;
    Blueprint->GetAllGraphs(AllGraphs);
    for (UEdGraph* Graph : AllGraphs)
    {
        if (Graph && Graph->GetName().Equals(GraphName, ESearchCase::IgnoreCase))
        {
            return Graph;
        }
    }

    return nullptr;
}

UEdGraphNode* FUnrealMCPCommonUtils::FindNodeByGuid(UBlueprint* Blueprint, const FString& NodeGuid, const FString& GraphName, UEdGraph** OutGraph)
{
    if (!Blueprint)
    {
        return nullptr;
    }

    TArray<UEdGraph*> GraphsToSearch;
    if (!GraphName.IsEmpty())
    {
        if (UEdGraph* Graph = FindGraphByName(Blueprint, GraphName))
        {
            GraphsToSearch.Add(Graph);
        }
    }
    else
    {
        Blueprint->GetAllGraphs(GraphsToSearch);
    }

    for (UEdGraph* Graph : GraphsToSearch)
    {
        if (!Graph)
        {
            continue;
        }
        for (UEdGraphNode* Node : Graph->Nodes)
        {
            if (Node && Node->NodeGuid.ToString() == NodeGuid)
            {
                if (OutGraph)
                {
                    *OutGraph = Graph;
                }
                return Node;
            }
        }
    }

    return nullptr;
}

bool FUnrealMCPCommonUtils::ParsePinType(const FString& TypeString, FEdGraphPinType& OutPinType, FString& OutError)
{
    FString Type = TypeString;
    Type.TrimStartAndEndInline();

    OutPinType = FEdGraphPinType();

    // Dizi sozdizimi — "Array<Inner>" or "Inner[]"
    if (Type.StartsWith(TEXT("Array<"), ESearchCase::IgnoreCase) && Type.EndsWith(TEXT(">")))
    {
        FString Inner = Type.Mid(6, Type.Len() - 7);
        if (!ParsePinType(Inner, OutPinType, OutError))
        {
            return false;
        }
        OutPinType.ContainerType = EPinContainerType::Array;
        return true;
    }
    if (Type.EndsWith(TEXT("[]")))
    {
        FString Inner = Type.LeftChop(2);
        if (!ParsePinType(Inner, OutPinType, OutError))
        {
            return false;
        }
        OutPinType.ContainerType = EPinContainerType::Array;
        return true;
    }

    auto Is = [&Type](const TCHAR* Name) { return Type.Equals(Name, ESearchCase::IgnoreCase); };

    if (Is(TEXT("Boolean")) || Is(TEXT("Bool")))
    {
        OutPinType.PinCategory = UEdGraphSchema_K2::PC_Boolean;
        return true;
    }
    if (Is(TEXT("Byte")))
    {
        OutPinType.PinCategory = UEdGraphSchema_K2::PC_Byte;
        return true;
    }
    if (Is(TEXT("Integer")) || Is(TEXT("Int")) || Is(TEXT("Int32")))
    {
        OutPinType.PinCategory = UEdGraphSchema_K2::PC_Int;
        return true;
    }
    if (Is(TEXT("Integer64")) || Is(TEXT("Int64")))
    {
        OutPinType.PinCategory = UEdGraphSchema_K2::PC_Int64;
        return true;
    }
    if (Is(TEXT("Float")) || Is(TEXT("Double")) || Is(TEXT("Real")))
    {
        // Blueprint reals are doubles since UE5
        OutPinType.PinCategory = UEdGraphSchema_K2::PC_Real;
        OutPinType.PinSubCategory = UEdGraphSchema_K2::PC_Double;
        return true;
    }
    if (Is(TEXT("Name")))
    {
        OutPinType.PinCategory = UEdGraphSchema_K2::PC_Name;
        return true;
    }
    if (Is(TEXT("String")))
    {
        OutPinType.PinCategory = UEdGraphSchema_K2::PC_String;
        return true;
    }
    if (Is(TEXT("Text")))
    {
        OutPinType.PinCategory = UEdGraphSchema_K2::PC_Text;
        return true;
    }

    // Yaygin motor structlari
    UScriptStruct* KnownStruct = nullptr;
    if (Is(TEXT("Vector")))            { KnownStruct = TBaseStructure<FVector>::Get(); }
    else if (Is(TEXT("Vector2D")))     { KnownStruct = TBaseStructure<FVector2D>::Get(); }
    else if (Is(TEXT("Rotator")))      { KnownStruct = TBaseStructure<FRotator>::Get(); }
    else if (Is(TEXT("Transform")))    { KnownStruct = TBaseStructure<FTransform>::Get(); }
    else if (Is(TEXT("Color")))        { KnownStruct = TBaseStructure<FColor>::Get(); }
    else if (Is(TEXT("LinearColor")))  { KnownStruct = TBaseStructure<FLinearColor>::Get(); }

    if (KnownStruct)
    {
        OutPinType.PinCategory = UEdGraphSchema_K2::PC_Struct;
        OutPinType.PinSubCategoryObject = KnownStruct;
        return true;
    }

    // Explicit reference kinds: "Object:<class>", "Class:<class>", "SoftObject:<class>", "SoftClass:<class>"
    FString Kind, Target;
    if (Type.Split(TEXT(":"), &Kind, &Target))
    {
        Kind.TrimStartAndEndInline();
        Target.TrimStartAndEndInline();
        UClass* TargetClass = FindClassByName(Target);
        if (!TargetClass)
        {
            OutError = FString::Printf(TEXT("Could not resolve class '%s'"), *Target);
            return false;
        }
        OutPinType.PinSubCategoryObject = TargetClass;
        if (Kind.Equals(TEXT("Object"), ESearchCase::IgnoreCase))        { OutPinType.PinCategory = UEdGraphSchema_K2::PC_Object; }
        else if (Kind.Equals(TEXT("Class"), ESearchCase::IgnoreCase))     { OutPinType.PinCategory = UEdGraphSchema_K2::PC_Class; }
        else if (Kind.Equals(TEXT("SoftObject"), ESearchCase::IgnoreCase)){ OutPinType.PinCategory = UEdGraphSchema_K2::PC_SoftObject; }
        else if (Kind.Equals(TEXT("SoftClass"), ESearchCase::IgnoreCase)) { OutPinType.PinCategory = UEdGraphSchema_K2::PC_SoftClass; }
        else
        {
            OutError = FString::Printf(TEXT("Unknown reference kind '%s' (use Object/Class/SoftObject/SoftClass)"), *Kind);
            return false;
        }
        return true;
    }

    // Adiyla struct arama — user defined ve native structlar
    FString StructName = Type;
    StructName.RemoveFromStart(TEXT("F"));
    UScriptStruct* FoundStruct = FindFirstObject<UScriptStruct>(*Type, EFindFirstObjectOptions::None);
    if (!FoundStruct)
    {
        FoundStruct = FindFirstObject<UScriptStruct>(*StructName, EFindFirstObjectOptions::None);
    }
    if (!FoundStruct && Type.StartsWith(TEXT("/")))
    {
        FoundStruct = LoadObject<UScriptStruct>(nullptr, *Type);
    }
    if (FoundStruct)
    {
        OutPinType.PinCategory = UEdGraphSchema_K2::PC_Struct;
        OutPinType.PinSubCategoryObject = FoundStruct;
        return true;
    }

    // Enum by name
    if (UEnum* FoundEnum = FindFirstObject<UEnum>(*Type, EFindFirstObjectOptions::None))
    {
        OutPinType.PinCategory = UEdGraphSchema_K2::PC_Byte;
        OutPinType.PinSubCategoryObject = FoundEnum;
        return true;
    }

    // Fallback: any class name becomes an object reference
    if (UClass* FoundClass = FindClassByName(Type))
    {
        OutPinType.PinCategory = UEdGraphSchema_K2::PC_Object;
        OutPinType.PinSubCategoryObject = FoundClass;
        return true;
    }

    OutError = FString::Printf(TEXT("Unknown type: %s"), *TypeString);
    return false;
}

FString FUnrealMCPCommonUtils::PinTypeToString(const FEdGraphPinType& PinType)
{
    FString Base = PinType.PinCategory.ToString();
    if (PinType.PinSubCategoryObject.IsValid())
    {
        Base = FString::Printf(TEXT("%s:%s"), *Base, *PinType.PinSubCategoryObject->GetName());
    }
    else if (!PinType.PinSubCategory.IsNone())
    {
        Base = FString::Printf(TEXT("%s:%s"), *Base, *PinType.PinSubCategory.ToString());
    }
    if (PinType.ContainerType == EPinContainerType::Array) { Base = FString::Printf(TEXT("Array<%s>"), *Base); }
    else if (PinType.ContainerType == EPinContainerType::Set) { Base = FString::Printf(TEXT("Set<%s>"), *Base); }
    else if (PinType.ContainerType == EPinContainerType::Map) { Base = FString::Printf(TEXT("Map<%s>"), *Base); }
    if (PinType.bIsReference) { Base += TEXT("&"); }
    return Base;
}

TSharedPtr<FJsonObject> FUnrealMCPCommonUtils::PinToJson(UEdGraphPin* Pin)
{
    TSharedPtr<FJsonObject> PinObj = MakeShared<FJsonObject>();
    if (!Pin)
    {
        return PinObj;
    }

    PinObj->SetStringField(TEXT("name"), Pin->PinName.ToString());
    PinObj->SetStringField(TEXT("display_name"), Pin->GetDisplayName().ToString());
    PinObj->SetStringField(TEXT("direction"), Pin->Direction == EGPD_Input ? TEXT("input") : TEXT("output"));
    PinObj->SetStringField(TEXT("type"), PinTypeToString(Pin->PinType));
    PinObj->SetBoolField(TEXT("is_exec"), Pin->PinType.PinCategory == UEdGraphSchema_K2::PC_Exec);
    PinObj->SetBoolField(TEXT("is_hidden"), Pin->bHidden);

    if (!Pin->DefaultValue.IsEmpty())
    {
        PinObj->SetStringField(TEXT("default_value"), Pin->DefaultValue);
    }
    if (Pin->DefaultObject)
    {
        PinObj->SetStringField(TEXT("default_object"), Pin->DefaultObject->GetPathName());
    }
    if (!Pin->DefaultTextValue.IsEmpty())
    {
        PinObj->SetStringField(TEXT("default_text"), Pin->DefaultTextValue.ToString());
    }

    TArray<TSharedPtr<FJsonValue>> Links;
    for (UEdGraphPin* Linked : Pin->LinkedTo)
    {
        if (Linked && Linked->GetOwningNode())
        {
            TSharedPtr<FJsonObject> LinkObj = MakeShared<FJsonObject>();
            LinkObj->SetStringField(TEXT("node_id"), Linked->GetOwningNode()->NodeGuid.ToString());
            LinkObj->SetStringField(TEXT("pin"), Linked->PinName.ToString());
            Links.Add(MakeShared<FJsonValueObject>(LinkObj));
        }
    }
    PinObj->SetArrayField(TEXT("connections"), Links);

    return PinObj;
}

TSharedPtr<FJsonObject> FUnrealMCPCommonUtils::NodeToJson(UEdGraphNode* Node, bool bIncludePins)
{
    TSharedPtr<FJsonObject> NodeObj = MakeShared<FJsonObject>();
    if (!Node)
    {
        return NodeObj;
    }

    NodeObj->SetStringField(TEXT("node_id"), Node->NodeGuid.ToString());
    NodeObj->SetStringField(TEXT("node_class"), Node->GetClass()->GetName());
    NodeObj->SetStringField(TEXT("title"), Node->GetNodeTitle(ENodeTitleType::ListView).ToString());
    TArray<TSharedPtr<FJsonValue>> Pos;
    Pos.Add(MakeShared<FJsonValueNumber>(Node->NodePosX));
    Pos.Add(MakeShared<FJsonValueNumber>(Node->NodePosY));
    NodeObj->SetArrayField(TEXT("position"), Pos);

    if (!Node->NodeComment.IsEmpty())
    {
        NodeObj->SetStringField(TEXT("comment"), Node->NodeComment);
    }

    // Node turune ozel faydali alanlar
    if (UK2Node_Event* EventNode = Cast<UK2Node_Event>(Node))
    {
        NodeObj->SetStringField(TEXT("event_name"), EventNode->EventReference.GetMemberName().ToString());
    }
    else if (UK2Node_CallFunction* FuncNode = Cast<UK2Node_CallFunction>(Node))
    {
        NodeObj->SetStringField(TEXT("function_name"), FuncNode->FunctionReference.GetMemberName().ToString());
        if (UClass* MemberClass = FuncNode->FunctionReference.GetMemberParentClass())
        {
            NodeObj->SetStringField(TEXT("function_owner"), MemberClass->GetName());
        }
    }
    else if (UK2Node_VariableGet* GetNode = Cast<UK2Node_VariableGet>(Node))
    {
        NodeObj->SetStringField(TEXT("variable_name"), GetNode->VariableReference.GetMemberName().ToString());
    }
    else if (UK2Node_VariableSet* SetNode = Cast<UK2Node_VariableSet>(Node))
    {
        NodeObj->SetStringField(TEXT("variable_name"), SetNode->VariableReference.GetMemberName().ToString());
    }

    if (bIncludePins)
    {
        TArray<TSharedPtr<FJsonValue>> PinArray;
        for (UEdGraphPin* Pin : Node->Pins)
        {
            PinArray.Add(MakeShared<FJsonValueObject>(PinToJson(Pin)));
        }
        NodeObj->SetArrayField(TEXT("pins"), PinArray);
    }

    return NodeObj;
}

TSharedPtr<FJsonObject> FUnrealMCPCommonUtils::GraphToJson(UEdGraph* Graph, bool bIncludeNodes)
{
    TSharedPtr<FJsonObject> GraphObj = MakeShared<FJsonObject>();
    if (!Graph)
    {
        return GraphObj;
    }

    GraphObj->SetStringField(TEXT("graph_name"), Graph->GetName());
    GraphObj->SetStringField(TEXT("schema"), Graph->Schema ? Graph->Schema->GetName() : TEXT(""));
    GraphObj->SetNumberField(TEXT("node_count"), Graph->Nodes.Num());

    if (bIncludeNodes)
    {
        TArray<TSharedPtr<FJsonValue>> NodeArray;
        for (UEdGraphNode* Node : Graph->Nodes)
        {
            if (Node)
            {
                NodeArray.Add(MakeShared<FJsonValueObject>(NodeToJson(Node, true)));
            }
        }
        GraphObj->SetArrayField(TEXT("nodes"), NodeArray);
    }

    return GraphObj;
}

bool FUnrealMCPCommonUtils::SetPinDefault(UEdGraphPin* Pin, const TSharedPtr<FJsonValue>& Value, FString& OutError)
{
    if (!Pin || !Value.IsValid())
    {
        OutError = TEXT("Invalid pin or value");
        return false;
    }

    UEdGraphNode* Node = Pin->GetOwningNode();
    const UEdGraphSchema_K2* Schema = Node && Node->GetGraph() ? Cast<const UEdGraphSchema_K2>(Node->GetGraph()->GetSchema()) : nullptr;

    // Object/class referanslari — resolve and set as default object
    if (Pin->PinType.PinCategory == UEdGraphSchema_K2::PC_Class ||
        Pin->PinType.PinCategory == UEdGraphSchema_K2::PC_Object)
    {
        if (Value->Type != EJson::String)
        {
            OutError = TEXT("Object/class pins take a string (class name or asset path)");
            return false;
        }
        const FString RefString = Value->AsString();
        UObject* DefaultObject = nullptr;
        if (Pin->PinType.PinCategory == UEdGraphSchema_K2::PC_Class)
        {
            DefaultObject = FindClassByName(RefString);
        }
        else
        {
            DefaultObject = LoadObject<UObject>(nullptr, *RefString);
        }
        if (!DefaultObject)
        {
            OutError = FString::Printf(TEXT("Could not resolve reference '%s'"), *RefString);
            return false;
        }
        if (Schema)
        {
            Schema->TrySetDefaultObject(*Pin, DefaultObject);
            if (Pin->DefaultObject != DefaultObject)
            {
                OutError = FString::Printf(TEXT("Schema rejected default object '%s' for pin '%s'"), *RefString, *Pin->PinName.ToString());
                return false;
            }
        }
        else
        {
            Pin->DefaultObject = DefaultObject;
        }
        return true;
    }

    // JSON degerini pin'in bekledigi literal stringe cevir
    FString Literal;
    switch (Value->Type)
    {
        case EJson::Boolean:
            Literal = Value->AsBool() ? TEXT("true") : TEXT("false");
            break;
        case EJson::Number:
            if (Pin->PinType.PinCategory == UEdGraphSchema_K2::PC_Int ||
                Pin->PinType.PinCategory == UEdGraphSchema_K2::PC_Int64 ||
                Pin->PinType.PinCategory == UEdGraphSchema_K2::PC_Byte)
            {
                Literal = FString::Printf(TEXT("%lld"), (int64)FMath::RoundToDouble(Value->AsNumber()));
            }
            else
            {
                Literal = FString::SanitizeFloat(Value->AsNumber());
            }
            break;
        case EJson::String:
            Literal = Value->AsString();
            break;
        case EJson::Array:
        {
            const TArray<TSharedPtr<FJsonValue>>& Arr = Value->AsArray();
            UObject* SubObj = Pin->PinType.PinSubCategoryObject.Get();
            if (Arr.Num() == 3 && SubObj == TBaseStructure<FVector>::Get())
            {
                Literal = FString::Printf(TEXT("(X=%f,Y=%f,Z=%f)"), Arr[0]->AsNumber(), Arr[1]->AsNumber(), Arr[2]->AsNumber());
            }
            else if (Arr.Num() == 3 && SubObj == TBaseStructure<FRotator>::Get())
            {
                Literal = FString::Printf(TEXT("(Pitch=%f,Yaw=%f,Roll=%f)"), Arr[0]->AsNumber(), Arr[1]->AsNumber(), Arr[2]->AsNumber());
            }
            else if (Arr.Num() == 2 && SubObj == TBaseStructure<FVector2D>::Get())
            {
                Literal = FString::Printf(TEXT("(X=%f,Y=%f)"), Arr[0]->AsNumber(), Arr[1]->AsNumber());
            }
            else if (Arr.Num() == 4 && SubObj == TBaseStructure<FLinearColor>::Get())
            {
                Literal = FString::Printf(TEXT("(R=%f,G=%f,B=%f,A=%f)"), Arr[0]->AsNumber(), Arr[1]->AsNumber(), Arr[2]->AsNumber(), Arr[3]->AsNumber());
            }
            else
            {
                OutError = FString::Printf(TEXT("Unsupported array default for pin '%s' (%s)"), *Pin->PinName.ToString(), *PinTypeToString(Pin->PinType));
                return false;
            }
            break;
        }
        default:
            OutError = TEXT("Unsupported JSON value type for pin default");
            return false;
    }

    if (Schema)
    {
        Schema->TrySetDefaultValue(*Pin, Literal);
        // TrySetDefaultValue silently rejects invalid literals; verify it stuck
        if (!Pin->DefaultValue.Equals(Literal) && !Pin->GetDefaultAsString().Equals(Literal))
        {
            // Bazi kategoriler literali normalize eder (bool/float) — tekrar dene basit karsilastirmayla
            if (Pin->DefaultValue.IsEmpty())
            {
                OutError = FString::Printf(TEXT("Schema rejected default '%s' for pin '%s' (%s)"), *Literal, *Pin->PinName.ToString(), *PinTypeToString(Pin->PinType));
                return false;
            }
        }
    }
    else
    {
        Pin->DefaultValue = Literal;
    }

    return true;
}

UEdGraph* FUnrealMCPCommonUtils::FindOrCreateEventGraph(UBlueprint* Blueprint)
{
    if (!Blueprint)
    {
        return nullptr;
    }
    
    // Try to find the event graph
    for (UEdGraph* Graph : Blueprint->UbergraphPages)
    {
        if (Graph->GetName().Contains(TEXT("EventGraph")))
        {
            return Graph;
        }
    }
    
    // Create a new event graph if none exists
    UEdGraph* NewGraph = FBlueprintEditorUtils::CreateNewGraph(Blueprint, FName(TEXT("EventGraph")), UEdGraph::StaticClass(), UEdGraphSchema_K2::StaticClass());
    FBlueprintEditorUtils::AddUbergraphPage(Blueprint, NewGraph);
    return NewGraph;
}

// Blueprint node utilities
UK2Node_Event* FUnrealMCPCommonUtils::CreateEventNode(UEdGraph* Graph, const FString& EventName, const FVector2D& Position)
{
    if (!Graph)
    {
        return nullptr;
    }
    
    UBlueprint* Blueprint = FBlueprintEditorUtils::FindBlueprintForGraph(Graph);
    if (!Blueprint)
    {
        return nullptr;
    }
    
    // Check for existing event node with this exact name
    for (UEdGraphNode* Node : Graph->Nodes)
    {
        UK2Node_Event* EventNode = Cast<UK2Node_Event>(Node);
        if (EventNode && EventNode->EventReference.GetMemberName() == FName(*EventName))
        {
            UE_LOG(LogTemp, Display, TEXT("Using existing event node with name %s (ID: %s)"), 
                *EventName, *EventNode->NodeGuid.ToString());
            return EventNode;
        }
    }

    // No existing node found, create a new one
    UK2Node_Event* EventNode = nullptr;
    
    // Find the function to create the event
    UClass* BlueprintClass = Blueprint->GeneratedClass;
    UFunction* EventFunction = BlueprintClass->FindFunctionByName(FName(*EventName));
    
    if (EventFunction)
    {
        EventNode = NewObject<UK2Node_Event>(Graph);
        EventNode->EventReference.SetExternalMember(FName(*EventName), BlueprintClass);
        EventNode->NodePosX = Position.X;
        EventNode->NodePosY = Position.Y;
        Graph->AddNode(EventNode, true);
        EventNode->PostPlacedNewNode();
        EventNode->AllocateDefaultPins();
        UE_LOG(LogTemp, Display, TEXT("Created new event node with name %s (ID: %s)"), 
            *EventName, *EventNode->NodeGuid.ToString());
    }
    else
    {
        UE_LOG(LogTemp, Error, TEXT("Failed to find function for event name: %s"), *EventName);
    }
    
    return EventNode;
}

UK2Node_CallFunction* FUnrealMCPCommonUtils::CreateFunctionCallNode(UEdGraph* Graph, UFunction* Function, const FVector2D& Position)
{
    if (!Graph || !Function)
    {
        return nullptr;
    }
    
    UK2Node_CallFunction* FunctionNode = NewObject<UK2Node_CallFunction>(Graph);
    FunctionNode->SetFromFunction(Function);
    FunctionNode->NodePosX = Position.X;
    FunctionNode->NodePosY = Position.Y;
    Graph->AddNode(FunctionNode, true);
    FunctionNode->CreateNewGuid();
    FunctionNode->PostPlacedNewNode();
    FunctionNode->AllocateDefaultPins();
    
    return FunctionNode;
}

UK2Node_VariableGet* FUnrealMCPCommonUtils::CreateVariableGetNode(UEdGraph* Graph, UBlueprint* Blueprint, const FString& VariableName, const FVector2D& Position)
{
    if (!Graph || !Blueprint)
    {
        return nullptr;
    }
    
    UK2Node_VariableGet* VariableGetNode = NewObject<UK2Node_VariableGet>(Graph);
    
    FName VarName(*VariableName);
    FProperty* Property = FindFProperty<FProperty>(Blueprint->GeneratedClass, VarName);
    
    if (Property)
    {
        VariableGetNode->VariableReference.SetFromField<FProperty>(Property, false);
        VariableGetNode->NodePosX = Position.X;
        VariableGetNode->NodePosY = Position.Y;
        Graph->AddNode(VariableGetNode, true);
        VariableGetNode->PostPlacedNewNode();
        VariableGetNode->AllocateDefaultPins();
        
        return VariableGetNode;
    }
    
    return nullptr;
}

UK2Node_VariableSet* FUnrealMCPCommonUtils::CreateVariableSetNode(UEdGraph* Graph, UBlueprint* Blueprint, const FString& VariableName, const FVector2D& Position)
{
    if (!Graph || !Blueprint)
    {
        return nullptr;
    }
    
    UK2Node_VariableSet* VariableSetNode = NewObject<UK2Node_VariableSet>(Graph);
    
    FName VarName(*VariableName);
    FProperty* Property = FindFProperty<FProperty>(Blueprint->GeneratedClass, VarName);
    
    if (Property)
    {
        VariableSetNode->VariableReference.SetFromField<FProperty>(Property, false);
        VariableSetNode->NodePosX = Position.X;
        VariableSetNode->NodePosY = Position.Y;
        Graph->AddNode(VariableSetNode, true);
        VariableSetNode->PostPlacedNewNode();
        VariableSetNode->AllocateDefaultPins();
        
        return VariableSetNode;
    }
    
    return nullptr;
}

UK2Node_InputAction* FUnrealMCPCommonUtils::CreateInputActionNode(UEdGraph* Graph, const FString& ActionName, const FVector2D& Position)
{
    if (!Graph)
    {
        return nullptr;
    }
    
    UK2Node_InputAction* InputActionNode = NewObject<UK2Node_InputAction>(Graph);
    InputActionNode->InputActionName = FName(*ActionName);
    InputActionNode->NodePosX = Position.X;
    InputActionNode->NodePosY = Position.Y;
    Graph->AddNode(InputActionNode, true);
    InputActionNode->CreateNewGuid();
    InputActionNode->PostPlacedNewNode();
    InputActionNode->AllocateDefaultPins();
    
    return InputActionNode;
}

UK2Node_Self* FUnrealMCPCommonUtils::CreateSelfReferenceNode(UEdGraph* Graph, const FVector2D& Position)
{
    if (!Graph)
    {
        return nullptr;
    }
    
    UK2Node_Self* SelfNode = NewObject<UK2Node_Self>(Graph);
    SelfNode->NodePosX = Position.X;
    SelfNode->NodePosY = Position.Y;
    Graph->AddNode(SelfNode, true);
    SelfNode->CreateNewGuid();
    SelfNode->PostPlacedNewNode();
    SelfNode->AllocateDefaultPins();
    
    return SelfNode;
}

bool FUnrealMCPCommonUtils::ConnectGraphNodes(UEdGraph* Graph, UEdGraphNode* SourceNode, const FString& SourcePinName, 
                                           UEdGraphNode* TargetNode, const FString& TargetPinName)
{
    if (!Graph || !SourceNode || !TargetNode)
    {
        return false;
    }
    
    UEdGraphPin* SourcePin = FindPin(SourceNode, SourcePinName, EGPD_Output);
    UEdGraphPin* TargetPin = FindPin(TargetNode, TargetPinName, EGPD_Input);

    if (SourcePin && TargetPin)
    {
        // Semadan gecir — validates the link and inserts conversion nodes when needed
        if (const UEdGraphSchema* Schema = Graph->GetSchema())
        {
            if (Schema->TryCreateConnection(SourcePin, TargetPin))
            {
                return true;
            }
            const FPinConnectionResponse Response = Schema->CanCreateConnection(SourcePin, TargetPin);
            UE_LOG(LogTemp, Warning, TEXT("ConnectGraphNodes: schema refused %s -> %s: %s"),
                *SourcePin->PinName.ToString(), *TargetPin->PinName.ToString(), *Response.Message.ToString());
            return false;
        }
        SourcePin->MakeLinkTo(TargetPin);
        return true;
    }

    return false;
}

UEdGraphPin* FUnrealMCPCommonUtils::FindPin(UEdGraphNode* Node, const FString& PinName, EEdGraphPinDirection Direction)
{
    if (!Node)
    {
        return nullptr;
    }
    
    // Log all pins for debugging
    UE_LOG(LogTemp, Display, TEXT("FindPin: Looking for pin '%s' (Direction: %d) in node '%s'"), 
           *PinName, (int32)Direction, *Node->GetName());
    
    for (UEdGraphPin* Pin : Node->Pins)
    {
        UE_LOG(LogTemp, Display, TEXT("  - Available pin: '%s', Direction: %d, Category: %s"), 
               *Pin->PinName.ToString(), (int32)Pin->Direction, *Pin->PinType.PinCategory.ToString());
    }
    
    // First try exact match
    for (UEdGraphPin* Pin : Node->Pins)
    {
        if (Pin->PinName.ToString() == PinName && (Direction == EGPD_MAX || Pin->Direction == Direction))
        {
            UE_LOG(LogTemp, Display, TEXT("  - Found exact matching pin: '%s'"), *Pin->PinName.ToString());
            return Pin;
        }
    }
    
    // If no exact match and we're looking for a component reference, try case-insensitive match
    for (UEdGraphPin* Pin : Node->Pins)
    {
        if (Pin->PinName.ToString().Equals(PinName, ESearchCase::IgnoreCase) && 
            (Direction == EGPD_MAX || Pin->Direction == Direction))
        {
            UE_LOG(LogTemp, Display, TEXT("  - Found case-insensitive matching pin: '%s'"), *Pin->PinName.ToString());
            return Pin;
        }
    }
    
    // If we're looking for a component output and didn't find it by name, try to find the first data output pin
    if (Direction == EGPD_Output && Cast<UK2Node_VariableGet>(Node) != nullptr)
    {
        for (UEdGraphPin* Pin : Node->Pins)
        {
            if (Pin->Direction == EGPD_Output && Pin->PinType.PinCategory != UEdGraphSchema_K2::PC_Exec)
            {
                UE_LOG(LogTemp, Display, TEXT("  - Found fallback data output pin: '%s'"), *Pin->PinName.ToString());
                return Pin;
            }
        }
    }
    
    UE_LOG(LogTemp, Warning, TEXT("  - No matching pin found for '%s'"), *PinName);
    return nullptr;
}

// Actor utilities
TSharedPtr<FJsonValue> FUnrealMCPCommonUtils::ActorToJson(AActor* Actor)
{
    if (!Actor)
    {
        return MakeShared<FJsonValueNull>();
    }
    
    TSharedPtr<FJsonObject> ActorObject = MakeShared<FJsonObject>();
    ActorObject->SetStringField(TEXT("name"), Actor->GetName());
    ActorObject->SetStringField(TEXT("class"), Actor->GetClass()->GetName());
    
    FVector Location = Actor->GetActorLocation();
    TArray<TSharedPtr<FJsonValue>> LocationArray;
    LocationArray.Add(MakeShared<FJsonValueNumber>(Location.X));
    LocationArray.Add(MakeShared<FJsonValueNumber>(Location.Y));
    LocationArray.Add(MakeShared<FJsonValueNumber>(Location.Z));
    ActorObject->SetArrayField(TEXT("location"), LocationArray);
    
    FRotator Rotation = Actor->GetActorRotation();
    TArray<TSharedPtr<FJsonValue>> RotationArray;
    RotationArray.Add(MakeShared<FJsonValueNumber>(Rotation.Pitch));
    RotationArray.Add(MakeShared<FJsonValueNumber>(Rotation.Yaw));
    RotationArray.Add(MakeShared<FJsonValueNumber>(Rotation.Roll));
    ActorObject->SetArrayField(TEXT("rotation"), RotationArray);
    
    FVector Scale = Actor->GetActorScale3D();
    TArray<TSharedPtr<FJsonValue>> ScaleArray;
    ScaleArray.Add(MakeShared<FJsonValueNumber>(Scale.X));
    ScaleArray.Add(MakeShared<FJsonValueNumber>(Scale.Y));
    ScaleArray.Add(MakeShared<FJsonValueNumber>(Scale.Z));
    ActorObject->SetArrayField(TEXT("scale"), ScaleArray);
    
    return MakeShared<FJsonValueObject>(ActorObject);
}

TSharedPtr<FJsonObject> FUnrealMCPCommonUtils::ActorToJsonObject(AActor* Actor, bool bDetailed)
{
    if (!Actor)
    {
        return nullptr;
    }
    
    TSharedPtr<FJsonObject> ActorObject = MakeShared<FJsonObject>();
    ActorObject->SetStringField(TEXT("name"), Actor->GetName());
    ActorObject->SetStringField(TEXT("class"), Actor->GetClass()->GetName());
    
    FVector Location = Actor->GetActorLocation();
    TArray<TSharedPtr<FJsonValue>> LocationArray;
    LocationArray.Add(MakeShared<FJsonValueNumber>(Location.X));
    LocationArray.Add(MakeShared<FJsonValueNumber>(Location.Y));
    LocationArray.Add(MakeShared<FJsonValueNumber>(Location.Z));
    ActorObject->SetArrayField(TEXT("location"), LocationArray);
    
    FRotator Rotation = Actor->GetActorRotation();
    TArray<TSharedPtr<FJsonValue>> RotationArray;
    RotationArray.Add(MakeShared<FJsonValueNumber>(Rotation.Pitch));
    RotationArray.Add(MakeShared<FJsonValueNumber>(Rotation.Yaw));
    RotationArray.Add(MakeShared<FJsonValueNumber>(Rotation.Roll));
    ActorObject->SetArrayField(TEXT("rotation"), RotationArray);
    
    FVector Scale = Actor->GetActorScale3D();
    TArray<TSharedPtr<FJsonValue>> ScaleArray;
    ScaleArray.Add(MakeShared<FJsonValueNumber>(Scale.X));
    ScaleArray.Add(MakeShared<FJsonValueNumber>(Scale.Y));
    ScaleArray.Add(MakeShared<FJsonValueNumber>(Scale.Z));
    ActorObject->SetArrayField(TEXT("scale"), ScaleArray);
    
    return ActorObject;
}

UK2Node_Event* FUnrealMCPCommonUtils::FindExistingEventNode(UEdGraph* Graph, const FString& EventName)
{
    if (!Graph)
    {
        return nullptr;
    }

    // Look for existing event nodes
    for (UEdGraphNode* Node : Graph->Nodes)
    {
        UK2Node_Event* EventNode = Cast<UK2Node_Event>(Node);
        if (EventNode && EventNode->EventReference.GetMemberName() == FName(*EventName))
        {
            UE_LOG(LogTemp, Display, TEXT("Found existing event node with name: %s"), *EventName);
            return EventNode;
        }
    }

    return nullptr;
}

bool FUnrealMCPCommonUtils::SetObjectProperty(UObject* Object, const FString& PropertyName, 
                                     const TSharedPtr<FJsonValue>& Value, FString& OutErrorMessage)
{
    if (!Object)
    {
        OutErrorMessage = TEXT("Invalid object");
        return false;
    }

    FProperty* Property = Object->GetClass()->FindPropertyByName(*PropertyName);
    if (!Property)
    {
        OutErrorMessage = FString::Printf(TEXT("Property not found: %s"), *PropertyName);
        return false;
    }

    void* PropertyAddr = Property->ContainerPtrToValuePtr<void>(Object);
    
    // Handle different property types
    if (Property->IsA<FBoolProperty>())
    {
        ((FBoolProperty*)Property)->SetPropertyValue(PropertyAddr, Value->AsBool());
        return true;
    }
    else if (Property->IsA<FIntProperty>())
    {
        int32 IntValue = static_cast<int32>(Value->AsNumber());
        FIntProperty* IntProperty = CastField<FIntProperty>(Property);
        if (IntProperty)
        {
            IntProperty->SetPropertyValue_InContainer(Object, IntValue);
            return true;
        }
    }
    else if (Property->IsA<FFloatProperty>())
    {
        ((FFloatProperty*)Property)->SetPropertyValue(PropertyAddr, Value->AsNumber());
        return true;
    }
    else if (Property->IsA<FStrProperty>())
    {
        ((FStrProperty*)Property)->SetPropertyValue(PropertyAddr, Value->AsString());
        return true;
    }
    else if (Property->IsA<FByteProperty>())
    {
        FByteProperty* ByteProp = CastField<FByteProperty>(Property);
        UEnum* EnumDef = ByteProp ? ByteProp->GetIntPropertyEnum() : nullptr;
        
        // If this is a TEnumAsByte property (has associated enum)
        if (EnumDef)
        {
            // Handle numeric value
            if (Value->Type == EJson::Number)
            {
                uint8 ByteValue = static_cast<uint8>(Value->AsNumber());
                ByteProp->SetPropertyValue(PropertyAddr, ByteValue);
                
                UE_LOG(LogTemp, Display, TEXT("Setting enum property %s to numeric value: %d"), 
                      *PropertyName, ByteValue);
                return true;
            }
            // Handle string enum value
            else if (Value->Type == EJson::String)
            {
                FString EnumValueName = Value->AsString();
                
                // Try to convert numeric string to number first
                if (EnumValueName.IsNumeric())
                {
                    uint8 ByteValue = FCString::Atoi(*EnumValueName);
                    ByteProp->SetPropertyValue(PropertyAddr, ByteValue);
                    
                    UE_LOG(LogTemp, Display, TEXT("Setting enum property %s to numeric string value: %s -> %d"), 
                          *PropertyName, *EnumValueName, ByteValue);
                    return true;
                }
                
                // Handle qualified enum names (e.g., "Player0" or "EAutoReceiveInput::Player0")
                if (EnumValueName.Contains(TEXT("::")))
                {
                    EnumValueName.Split(TEXT("::"), nullptr, &EnumValueName);
                }
                
                int64 EnumValue = EnumDef->GetValueByNameString(EnumValueName);
                if (EnumValue == INDEX_NONE)
                {
                    // Try with full name as fallback
                    EnumValue = EnumDef->GetValueByNameString(Value->AsString());
                }
                
                if (EnumValue != INDEX_NONE)
                {
                    ByteProp->SetPropertyValue(PropertyAddr, static_cast<uint8>(EnumValue));
                    
                    UE_LOG(LogTemp, Display, TEXT("Setting enum property %s to name value: %s -> %lld"), 
                          *PropertyName, *EnumValueName, EnumValue);
                    return true;
                }
                else
                {
                    // Log all possible enum values for debugging
                    UE_LOG(LogTemp, Warning, TEXT("Could not find enum value for '%s'. Available options:"), *EnumValueName);
                    for (int32 i = 0; i < EnumDef->NumEnums(); i++)
                    {
                        UE_LOG(LogTemp, Warning, TEXT("  - %s (value: %d)"), 
                               *EnumDef->GetNameStringByIndex(i), EnumDef->GetValueByIndex(i));
                    }
                    
                    OutErrorMessage = FString::Printf(TEXT("Could not find enum value for '%s'"), *EnumValueName);
                    return false;
                }
            }
        }
        else
        {
            // Regular byte property
            uint8 ByteValue = static_cast<uint8>(Value->AsNumber());
            ByteProp->SetPropertyValue(PropertyAddr, ByteValue);
            return true;
        }
    }
    else if (Property->IsA<FEnumProperty>())
    {
        FEnumProperty* EnumProp = CastField<FEnumProperty>(Property);
        UEnum* EnumDef = EnumProp ? EnumProp->GetEnum() : nullptr;
        FNumericProperty* UnderlyingNumericProp = EnumProp ? EnumProp->GetUnderlyingProperty() : nullptr;
        
        if (EnumDef && UnderlyingNumericProp)
        {
            // Handle numeric value
            if (Value->Type == EJson::Number)
            {
                int64 EnumValue = static_cast<int64>(Value->AsNumber());
                UnderlyingNumericProp->SetIntPropertyValue(PropertyAddr, EnumValue);
                
                UE_LOG(LogTemp, Display, TEXT("Setting enum property %s to numeric value: %lld"), 
                      *PropertyName, EnumValue);
                return true;
            }
            // Handle string enum value
            else if (Value->Type == EJson::String)
            {
                FString EnumValueName = Value->AsString();
                
                // Try to convert numeric string to number first
                if (EnumValueName.IsNumeric())
                {
                    int64 EnumValue = FCString::Atoi64(*EnumValueName);
                    UnderlyingNumericProp->SetIntPropertyValue(PropertyAddr, EnumValue);
                    
                    UE_LOG(LogTemp, Display, TEXT("Setting enum property %s to numeric string value: %s -> %lld"), 
                          *PropertyName, *EnumValueName, EnumValue);
                    return true;
                }
                
                // Handle qualified enum names
                if (EnumValueName.Contains(TEXT("::")))
                {
                    EnumValueName.Split(TEXT("::"), nullptr, &EnumValueName);
                }
                
                int64 EnumValue = EnumDef->GetValueByNameString(EnumValueName);
                if (EnumValue == INDEX_NONE)
                {
                    // Try with full name as fallback
                    EnumValue = EnumDef->GetValueByNameString(Value->AsString());
                }
                
                if (EnumValue != INDEX_NONE)
                {
                    UnderlyingNumericProp->SetIntPropertyValue(PropertyAddr, EnumValue);
                    
                    UE_LOG(LogTemp, Display, TEXT("Setting enum property %s to name value: %s -> %lld"), 
                          *PropertyName, *EnumValueName, EnumValue);
                    return true;
                }
                else
                {
                    // Log all possible enum values for debugging
                    UE_LOG(LogTemp, Warning, TEXT("Could not find enum value for '%s'. Available options:"), *EnumValueName);
                    for (int32 i = 0; i < EnumDef->NumEnums(); i++)
                    {
                        UE_LOG(LogTemp, Warning, TEXT("  - %s (value: %d)"), 
                               *EnumDef->GetNameStringByIndex(i), EnumDef->GetValueByIndex(i));
                    }
                    
                    OutErrorMessage = FString::Printf(TEXT("Could not find enum value for '%s'"), *EnumValueName);
                    return false;
                }
            }
        }
    }
    
    OutErrorMessage = FString::Printf(TEXT("Unsupported property type: %s for property %s"), 
                                    *Property->GetClass()->GetName(), *PropertyName);
    return false;
} 