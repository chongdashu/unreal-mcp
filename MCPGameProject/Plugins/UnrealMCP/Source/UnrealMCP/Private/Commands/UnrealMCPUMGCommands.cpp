#include "Commands/UnrealMCPUMGCommands.h"
#include "Commands/UnrealMCPCommonUtils.h"
#include "Editor.h"
#include "EditorAssetLibrary.h"
#include "AssetRegistry/AssetRegistryModule.h"
#include "Blueprint/UserWidget.h"
#include "Components/TextBlock.h"
#include "WidgetBlueprint.h"
// We'll create widgets using regular Factory classes
#include "Factories/Factory.h"
// Remove problematic includes that don't exist in UE 5.5
// #include "UMGEditorSubsystem.h"
// #include "WidgetBlueprintFactory.h"
#include "WidgetBlueprintEditor.h"
#include "Blueprint/WidgetTree.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "JsonObjectConverter.h"
#include "Kismet2/BlueprintEditorUtils.h"
#include "Components/Button.h"
#include "K2Node_FunctionEntry.h"
#include "K2Node_CallFunction.h"
#include "K2Node_VariableGet.h"
#include "K2Node_VariableSet.h"
#include "Kismet/GameplayStatics.h"
#include "Kismet2/KismetEditorUtilities.h"
#include "K2Node_Event.h"
#include "Components/PanelWidget.h"
#include "Components/Widget.h"
#include "Blueprint/UserWidget.h"
#include <initializer_list>

// --- Yardimci fonksiyonlar (file-local) — shared across the UMG handlers ---
namespace
{
	// Read the first present key from a candidate list — tolerates the Python/C++ key drift
	bool GetStringFromAnyKey(const TSharedPtr<FJsonObject>& Params, std::initializer_list<const TCHAR*> Keys, FString& Out)
	{
		for (const TCHAR* Key : Keys)
		{
			if (Params->TryGetStringField(Key, Out))
			{
				return true;
			}
		}
		return false;
	}

	// Locate the target Widget Blueprint from whatever key the caller used, in any content folder.
	// Reuses the asset-registry search so /Game/Widgets is no longer assumed.
	UWidgetBlueprint* ResolveWidgetBlueprint(const TSharedPtr<FJsonObject>& Params, FString& OutError)
	{
		FString BlueprintName;
		if (!GetStringFromAnyKey(Params, { TEXT("blueprint_name"), TEXT("widget_name"), TEXT("name") }, BlueprintName))
		{
			OutError = TEXT("Missing widget blueprint name (expected 'widget_name' or 'blueprint_name')");
			return nullptr;
		}

		UBlueprint* Blueprint = FUnrealMCPCommonUtils::FindBlueprint(BlueprintName);
		UWidgetBlueprint* WidgetBlueprint = Cast<UWidgetBlueprint>(Blueprint);
		if (!WidgetBlueprint)
		{
			OutError = FString::Printf(TEXT("Widget Blueprint '%s' not found"), *BlueprintName);
			return nullptr;
		}
		return WidgetBlueprint;
	}

	// Resolve a widget/user-widget class by name: bare or U-prefixed, from /Script/UMG or any loaded module.
	UClass* ResolveWidgetClass(const FString& ClassName, UClass* RequiredBase)
	{
		if (ClassName.IsEmpty())
		{
			return nullptr;
		}

		UClass* Found = FindFirstObject<UClass>(*ClassName, EFindFirstObjectOptions::None);
		if (!Found && !ClassName.StartsWith(TEXT("U")))
		{
			Found = FindFirstObject<UClass>(*(TEXT("U") + ClassName), EFindFirstObjectOptions::None);
		}
		if (!Found)
		{
			Found = LoadObject<UClass>(nullptr, *FString::Printf(TEXT("/Script/UMG.%s"), *ClassName));
		}
		if (!Found && ClassName.StartsWith(TEXT("/")))
		{
			Found = LoadObject<UClass>(nullptr, *ClassName);
		}

		if (Found && RequiredBase && !Found->IsChildOf(RequiredBase))
		{
			return nullptr;
		}
		return Found;
	}

	// Read an [X, Y] array parameter
	bool GetVector2DParam(const TSharedPtr<FJsonObject>& Params, const TCHAR* Field, FVector2D& Out)
	{
		const TArray<TSharedPtr<FJsonValue>>* Arr;
		if (Params->TryGetArrayField(Field, Arr) && Arr->Num() >= 2)
		{
			Out.X = (*Arr)[0]->AsNumber();
			Out.Y = (*Arr)[1]->AsNumber();
			return true;
		}
		return false;
	}

	// Place a freshly constructed widget under a named parent panel, or the root canvas by default.
	// Applies position/size when the resulting slot is a canvas slot.
	bool PlaceWidgetInParent(UWidgetBlueprint* WidgetBlueprint, UWidget* NewWidget, const FString& ParentName,
		const TSharedPtr<FJsonObject>& Params, FString& OutError)
	{
		UPanelWidget* ParentPanel = nullptr;
		if (!ParentName.IsEmpty())
		{
			ParentPanel = Cast<UPanelWidget>(WidgetBlueprint->WidgetTree->FindWidget(FName(*ParentName)));
			if (!ParentPanel)
			{
				OutError = FString::Printf(TEXT("Parent panel '%s' not found (must be a panel widget)"), *ParentName);
				return false;
			}
		}
		else
		{
			// Kok yoksa bir canvas olustur — ensures there is always somewhere to place children
			if (!WidgetBlueprint->WidgetTree->RootWidget)
			{
				UCanvasPanel* RootCanvas = WidgetBlueprint->WidgetTree->ConstructWidget<UCanvasPanel>(UCanvasPanel::StaticClass());
				WidgetBlueprint->WidgetTree->RootWidget = RootCanvas;
			}
			ParentPanel = Cast<UPanelWidget>(WidgetBlueprint->WidgetTree->RootWidget);
			if (!ParentPanel)
			{
				OutError = TEXT("Root widget is not a panel; pass 'parent_name' to target a panel widget");
				return false;
			}
		}

		UPanelSlot* Slot = ParentPanel->AddChild(NewWidget);
		if (!Slot)
		{
			OutError = TEXT("Failed to add widget to parent panel");
			return false;
		}

		if (UCanvasPanelSlot* CanvasSlot = Cast<UCanvasPanelSlot>(Slot))
		{
			FVector2D Position;
			if (GetVector2DParam(Params, TEXT("position"), Position))
			{
				CanvasSlot->SetPosition(Position);
			}
			FVector2D Size;
			if (GetVector2DParam(Params, TEXT("size"), Size))
			{
				CanvasSlot->SetSize(Size);
			}
		}
		return true;
	}
}

FUnrealMCPUMGCommands::FUnrealMCPUMGCommands()
{
}

TSharedPtr<FJsonObject> FUnrealMCPUMGCommands::HandleCommand(const FString& CommandName, const TSharedPtr<FJsonObject>& Params)
{
	if (CommandName == TEXT("create_umg_widget_blueprint"))
	{
		return HandleCreateUMGWidgetBlueprint(Params);
	}
	else if (CommandName == TEXT("add_text_block_to_widget"))
	{
		return HandleAddTextBlockToWidget(Params);
	}
	else if (CommandName == TEXT("add_widget_to_viewport"))
	{
		return HandleAddWidgetToViewport(Params);
	}
	else if (CommandName == TEXT("add_button_to_widget"))
	{
		return HandleAddButtonToWidget(Params);
	}
	else if (CommandName == TEXT("bind_widget_event"))
	{
		return HandleBindWidgetEvent(Params);
	}
	else if (CommandName == TEXT("set_text_block_binding"))
	{
		return HandleSetTextBlockBinding(Params);
	}
	else if (CommandName == TEXT("add_widget_to_widget"))
	{
		return HandleAddWidgetToWidget(Params);
	}
	else if (CommandName == TEXT("set_widget_property"))
	{
		return HandleSetWidgetProperty(Params);
	}

	return FUnrealMCPCommonUtils::CreateErrorResponse(FString::Printf(TEXT("Unknown UMG command: %s"), *CommandName));
}

TSharedPtr<FJsonObject> FUnrealMCPUMGCommands::HandleCreateUMGWidgetBlueprint(const TSharedPtr<FJsonObject>& Params)
{
	// Ad — accept the key the Python tool actually sends ("widget_name"), plus "name"
	FString BlueprintName;
	if (!GetStringFromAnyKey(Params, { TEXT("widget_name"), TEXT("name") }, BlueprintName))
	{
		return FUnrealMCPCommonUtils::CreateErrorResponse(TEXT("Missing 'widget_name' parameter"));
	}

	// Hedef klasor — honor the caller's path (was previously hardcoded to /Game/Widgets)
	FString FolderPath = TEXT("/Game/Widgets");
	Params->TryGetStringField(TEXT("path"), FolderPath);
	FolderPath.RemoveFromEnd(TEXT("/"));

	FString AssetName = BlueprintName;
	FString FullPath = FolderPath + TEXT("/") + AssetName;

	// Ust sinif — any UserWidget subclass, resolved by name; default UUserWidget
	UClass* ParentClass = UUserWidget::StaticClass();
	FString ParentClassName;
	if (Params->TryGetStringField(TEXT("parent_class"), ParentClassName) && !ParentClassName.IsEmpty()
		&& !ParentClassName.Equals(TEXT("UserWidget"), ESearchCase::IgnoreCase))
	{
		UClass* Resolved = ResolveWidgetClass(ParentClassName, UUserWidget::StaticClass());
		if (!Resolved)
		{
			return FUnrealMCPCommonUtils::CreateErrorResponse(FString::Printf(
				TEXT("Parent class '%s' not found or is not a UserWidget subclass"), *ParentClassName));
		}
		ParentClass = Resolved;
	}

	// Check if asset already exists
	if (UEditorAssetLibrary::DoesAssetExist(FullPath))
	{
		return FUnrealMCPCommonUtils::CreateErrorResponse(FString::Printf(TEXT("Widget Blueprint '%s' already exists"), *FullPath));
	}

	// Create package
	UPackage* Package = CreatePackage(*FullPath);
	if (!Package)
	{
		return FUnrealMCPCommonUtils::CreateErrorResponse(TEXT("Failed to create package"));
	}

	// Create Widget Blueprint using KismetEditorUtilities
	UBlueprint* NewBlueprint = FKismetEditorUtilities::CreateBlueprint(
		ParentClass,                 // Parent class
		Package,                     // Outer package
		FName(*AssetName),           // Blueprint name
		BPTYPE_Normal,               // Blueprint type
		UBlueprint::StaticClass(),   // Blueprint class
		UBlueprintGeneratedClass::StaticClass(), // Generated class
		FName("CreateUMGWidget")     // Creation method name
	);

	// Make sure the Blueprint was created successfully
	UWidgetBlueprint* WidgetBlueprint = Cast<UWidgetBlueprint>(NewBlueprint);
	if (!WidgetBlueprint)
	{
		return FUnrealMCPCommonUtils::CreateErrorResponse(TEXT("Failed to create Widget Blueprint"));
	}

	// Add a default Canvas Panel if one doesn't exist
	if (!WidgetBlueprint->WidgetTree->RootWidget)
	{
		UCanvasPanel* RootCanvas = WidgetBlueprint->WidgetTree->ConstructWidget<UCanvasPanel>(UCanvasPanel::StaticClass());
		WidgetBlueprint->WidgetTree->RootWidget = RootCanvas;
	}

	// Mark the package dirty and notify asset registry
	Package->MarkPackageDirty();
	FAssetRegistryModule::AssetCreated(WidgetBlueprint);

	// Compile the blueprint
	FKismetEditorUtilities::CompileBlueprint(WidgetBlueprint);

	// Create success response
	TSharedPtr<FJsonObject> ResultObj = MakeShared<FJsonObject>();
	ResultObj->SetBoolField(TEXT("success"), true);
	ResultObj->SetStringField(TEXT("name"), BlueprintName);
	ResultObj->SetStringField(TEXT("path"), FullPath);
	ResultObj->SetStringField(TEXT("parent_class"), ParentClass->GetName());
	return ResultObj;
}

TSharedPtr<FJsonObject> FUnrealMCPUMGCommands::HandleAddTextBlockToWidget(const TSharedPtr<FJsonObject>& Params)
{
	// Widget blueprint — resolved in any folder, from whichever name key the caller sent
	FString FindError;
	UWidgetBlueprint* WidgetBlueprint = ResolveWidgetBlueprint(Params, FindError);
	if (!WidgetBlueprint)
	{
		return FUnrealMCPCommonUtils::CreateErrorResponse(FindError);
	}

	// Cocuk eleman adi — Python sends "text_block_name"; keep "widget_name" for compatibility
	FString ElementName;
	if (!GetStringFromAnyKey(Params, { TEXT("text_block_name"), TEXT("element_name"), TEXT("widget_name") }, ElementName))
	{
		return FUnrealMCPCommonUtils::CreateErrorResponse(TEXT("Missing 'text_block_name' parameter"));
	}

	// Get optional parameters
	FString InitialText = TEXT("New Text Block");
	Params->TryGetStringField(TEXT("text"), InitialText);

	// Create Text Block widget
	UTextBlock* TextBlock = WidgetBlueprint->WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), *ElementName);
	if (!TextBlock)
	{
		return FUnrealMCPCommonUtils::CreateErrorResponse(TEXT("Failed to create Text Block widget"));
	}

	TextBlock->SetText(FText::FromString(InitialText));

	// Font boyutu ve renk — honor the values the Python tool already sends
	int32 FontSize = 0;
	if (Params->TryGetNumberField(TEXT("font_size"), FontSize) && FontSize > 0)
	{
		FSlateFontInfo FontInfo = TextBlock->GetFont();
		FontInfo.Size = FontSize;
		TextBlock->SetFont(FontInfo);
	}
	const TArray<TSharedPtr<FJsonValue>>* ColorArr;
	if (Params->TryGetArrayField(TEXT("color"), ColorArr) && ColorArr->Num() >= 3)
	{
		const float A = ColorArr->Num() >= 4 ? (*ColorArr)[3]->AsNumber() : 1.0f;
		TextBlock->SetColorAndOpacity(FSlateColor(FLinearColor(
			(*ColorArr)[0]->AsNumber(), (*ColorArr)[1]->AsNumber(), (*ColorArr)[2]->AsNumber(), A)));
	}

	// Ebeveyn panele yerlestir — root canvas by default, or a named panel via 'parent_name'
	FString ParentName;
	Params->TryGetStringField(TEXT("parent_name"), ParentName);
	FString PlaceError;
	if (!PlaceWidgetInParent(WidgetBlueprint, TextBlock, ParentName, Params, PlaceError))
	{
		return FUnrealMCPCommonUtils::CreateErrorResponse(PlaceError);
	}

	WidgetBlueprint->MarkPackageDirty();
	FKismetEditorUtilities::CompileBlueprint(WidgetBlueprint);

	TSharedPtr<FJsonObject> ResultObj = MakeShared<FJsonObject>();
	ResultObj->SetBoolField(TEXT("success"), true);
	ResultObj->SetStringField(TEXT("widget_name"), ElementName);
	ResultObj->SetStringField(TEXT("text"), InitialText);
	return ResultObj;
}

TSharedPtr<FJsonObject> FUnrealMCPUMGCommands::HandleAddWidgetToViewport(const TSharedPtr<FJsonObject>& Params)
{
	// Widget blueprint — resolved in any folder, from whichever name key the caller sent
	FString FindError;
	UWidgetBlueprint* WidgetBlueprint = ResolveWidgetBlueprint(Params, FindError);
	if (!WidgetBlueprint)
	{
		return FUnrealMCPCommonUtils::CreateErrorResponse(FindError);
	}

	// Get optional Z-order parameter
	int32 ZOrder = 0;
	Params->TryGetNumberField(TEXT("z_order"), ZOrder);

	// Create widget instance
	UClass* WidgetClass = WidgetBlueprint->GeneratedClass;
	if (!WidgetClass)
	{
		return FUnrealMCPCommonUtils::CreateErrorResponse(TEXT("Failed to get widget class"));
	}

	// Note: This creates the widget but doesn't add it to viewport
	// The actual addition to viewport should be done through Blueprint nodes
	// as it requires a game context

	// Create success response with instructions
	TSharedPtr<FJsonObject> ResultObj = MakeShared<FJsonObject>();
	ResultObj->SetBoolField(TEXT("success"), true);
	ResultObj->SetStringField(TEXT("blueprint_name"), WidgetBlueprint->GetName());
	ResultObj->SetStringField(TEXT("class_path"), WidgetClass->GetPathName());
	ResultObj->SetNumberField(TEXT("z_order"), ZOrder);
	ResultObj->SetStringField(TEXT("note"), TEXT("Widget class ready. Use CreateWidget and AddToViewport nodes in Blueprint to display in game."));
	return ResultObj;
}

TSharedPtr<FJsonObject> FUnrealMCPUMGCommands::HandleAddButtonToWidget(const TSharedPtr<FJsonObject>& Params)
{
	TSharedPtr<FJsonObject> Response = MakeShared<FJsonObject>();

	// Widget blueprint — resolved in any folder, from whichever name key the caller sent
	FString FindError;
	UWidgetBlueprint* WidgetBlueprint = ResolveWidgetBlueprint(Params, FindError);
	if (!WidgetBlueprint)
	{
		return FUnrealMCPCommonUtils::CreateErrorResponse(FindError);
	}

	// Cocuk eleman adi — Python sends "button_name"; keep "widget_name" for compatibility
	FString ElementName;
	if (!GetStringFromAnyKey(Params, { TEXT("button_name"), TEXT("element_name"), TEXT("widget_name") }, ElementName))
	{
		return FUnrealMCPCommonUtils::CreateErrorResponse(TEXT("Missing 'button_name' parameter"));
	}

	FString ButtonText;
	Params->TryGetStringField(TEXT("text"), ButtonText);

	// Create Button widget in the widget tree (not on the CDO)
	UButton* Button = WidgetBlueprint->WidgetTree->ConstructWidget<UButton>(UButton::StaticClass(), *ElementName);
	if (!Button)
	{
		return FUnrealMCPCommonUtils::CreateErrorResponse(TEXT("Failed to create Button widget"));
	}

	// Optional label text as a child text block
	if (!ButtonText.IsEmpty())
	{
		UTextBlock* ButtonTextBlock = WidgetBlueprint->WidgetTree->ConstructWidget<UTextBlock>(
			UTextBlock::StaticClass(), *(ElementName + TEXT("_Text")));
		if (ButtonTextBlock)
		{
			ButtonTextBlock->SetText(FText::FromString(ButtonText));
			Button->AddChild(ButtonTextBlock);
		}
	}

	// Ebeveyn panele yerlestir — root canvas by default, or a named panel via 'parent_name'
	FString ParentName;
	Params->TryGetStringField(TEXT("parent_name"), ParentName);
	FString PlaceError;
	if (!PlaceWidgetInParent(WidgetBlueprint, Button, ParentName, Params, PlaceError))
	{
		return FUnrealMCPCommonUtils::CreateErrorResponse(PlaceError);
	}

	WidgetBlueprint->MarkPackageDirty();
	FKismetEditorUtilities::CompileBlueprint(WidgetBlueprint);

	Response->SetBoolField(TEXT("success"), true);
	Response->SetStringField(TEXT("widget_name"), ElementName);
	return Response;
}

TSharedPtr<FJsonObject> FUnrealMCPUMGCommands::HandleBindWidgetEvent(const TSharedPtr<FJsonObject>& Params)
{
	TSharedPtr<FJsonObject> Response = MakeShared<FJsonObject>();

	// Widget blueprint — resolved in any folder, from whichever name key the caller sent
	FString FindError;
	UWidgetBlueprint* WidgetBlueprint = ResolveWidgetBlueprint(Params, FindError);
	if (!WidgetBlueprint)
	{
		return FUnrealMCPCommonUtils::CreateErrorResponse(FindError);
	}

	// Bilesen adi — Python sends "widget_component_name"; keep "widget_name" for compatibility
	FString WidgetName;
	if (!GetStringFromAnyKey(Params, { TEXT("widget_component_name"), TEXT("component_name"), TEXT("widget_name") }, WidgetName))
	{
		return FUnrealMCPCommonUtils::CreateErrorResponse(TEXT("Missing 'widget_component_name' parameter"));
	}

	FString EventName;
	if (!Params->TryGetStringField(TEXT("event_name"), EventName))
	{
		return FUnrealMCPCommonUtils::CreateErrorResponse(TEXT("Missing 'event_name' parameter"));
	}

	// Create the event graph if it doesn't exist
	UEdGraph* EventGraph = FBlueprintEditorUtils::FindEventGraph(WidgetBlueprint);
	if (!EventGraph)
	{
		Response->SetStringField(TEXT("error"), TEXT("Failed to find or create event graph"));
		return Response;
	}

	// Find the widget in the blueprint
	UWidget* Widget = WidgetBlueprint->WidgetTree->FindWidget(*WidgetName);
	if (!Widget)
	{
		Response->SetStringField(TEXT("error"), FString::Printf(TEXT("Failed to find widget: %s"), *WidgetName));
		return Response;
	}

	// Create the event node (e.g., OnClicked for buttons)
	UK2Node_Event* EventNode = nullptr;
	
	// Find existing nodes first
	TArray<UK2Node_Event*> AllEventNodes;
	FBlueprintEditorUtils::GetAllNodesOfClass<UK2Node_Event>(WidgetBlueprint, AllEventNodes);
	
	for (UK2Node_Event* Node : AllEventNodes)
	{
		if (Node->CustomFunctionName == FName(*EventName) && Node->EventReference.GetMemberParentClass() == Widget->GetClass())
		{
			EventNode = Node;
			break;
		}
	}

	// If no existing node, create a new one
	if (!EventNode)
	{
		// Calculate position - place it below existing nodes
		float MaxHeight = 0.0f;
		for (UEdGraphNode* Node : EventGraph->Nodes)
		{
			MaxHeight = FMath::Max(MaxHeight, Node->NodePosY);
		}
		
		const FVector2D NodePos(200, MaxHeight + 200);

		// Call CreateNewBoundEventForClass, which returns void, so we can't capture the return value directly
		// We'll need to find the node after creating it
		FKismetEditorUtilities::CreateNewBoundEventForClass(
			Widget->GetClass(),
			FName(*EventName),
			WidgetBlueprint,
			nullptr  // We don't need a specific property binding
		);

		// Now find the newly created node
		TArray<UK2Node_Event*> UpdatedEventNodes;
		FBlueprintEditorUtils::GetAllNodesOfClass<UK2Node_Event>(WidgetBlueprint, UpdatedEventNodes);
		
		for (UK2Node_Event* Node : UpdatedEventNodes)
		{
			if (Node->CustomFunctionName == FName(*EventName) && Node->EventReference.GetMemberParentClass() == Widget->GetClass())
			{
				EventNode = Node;
				
				// Set position of the node
				EventNode->NodePosX = NodePos.X;
				EventNode->NodePosY = NodePos.Y;
				
				break;
			}
		}
	}

	if (!EventNode)
	{
		Response->SetStringField(TEXT("error"), TEXT("Failed to create event node"));
		return Response;
	}

	// Mark dirty and compile (the user can save from the editor)
	WidgetBlueprint->MarkPackageDirty();
	FKismetEditorUtilities::CompileBlueprint(WidgetBlueprint);

	Response->SetBoolField(TEXT("success"), true);
	Response->SetStringField(TEXT("event_name"), EventName);
	return Response;
}

TSharedPtr<FJsonObject> FUnrealMCPUMGCommands::HandleSetTextBlockBinding(const TSharedPtr<FJsonObject>& Params)
{
	TSharedPtr<FJsonObject> Response = MakeShared<FJsonObject>();

	// Widget blueprint — resolved in any folder, from whichever name key the caller sent
	FString FindError;
	UWidgetBlueprint* WidgetBlueprint = ResolveWidgetBlueprint(Params, FindError);
	if (!WidgetBlueprint)
	{
		return FUnrealMCPCommonUtils::CreateErrorResponse(FindError);
	}

	// Cocuk eleman adi — Python sends "text_block_name"; keep "widget_name" for compatibility
	FString WidgetName;
	if (!GetStringFromAnyKey(Params, { TEXT("text_block_name"), TEXT("widget_name") }, WidgetName))
	{
		return FUnrealMCPCommonUtils::CreateErrorResponse(TEXT("Missing 'text_block_name' parameter"));
	}

	// Baglanti adi — Python sends "binding_property"; keep "binding_name" for compatibility
	FString BindingName;
	if (!GetStringFromAnyKey(Params, { TEXT("binding_property"), TEXT("binding_name") }, BindingName))
	{
		return FUnrealMCPCommonUtils::CreateErrorResponse(TEXT("Missing 'binding_property' parameter"));
	}

	// Create a variable for binding if it doesn't exist
	FBlueprintEditorUtils::AddMemberVariable(
		WidgetBlueprint,
		FName(*BindingName),
		FEdGraphPinType(UEdGraphSchema_K2::PC_Text, NAME_None, nullptr, EPinContainerType::None, false, FEdGraphTerminalType())
	);

	// Find the TextBlock widget
	UTextBlock* TextBlock = Cast<UTextBlock>(WidgetBlueprint->WidgetTree->FindWidget(FName(*WidgetName)));
	if (!TextBlock)
	{
		Response->SetStringField(TEXT("error"), FString::Printf(TEXT("Failed to find TextBlock widget: %s"), *WidgetName));
		return Response;
	}

	// Create binding function
	const FString FunctionName = FString::Printf(TEXT("Get%s"), *BindingName);
	UEdGraph* FuncGraph = FBlueprintEditorUtils::CreateNewGraph(
		WidgetBlueprint,
		FName(*FunctionName),
		UEdGraph::StaticClass(),
		UEdGraphSchema_K2::StaticClass()
	);

	if (FuncGraph)
	{
		// Add the function to the blueprint with proper template parameter
		// Template requires null for last parameter when not using a signature-source
		FBlueprintEditorUtils::AddFunctionGraph<UClass>(WidgetBlueprint, FuncGraph, false, nullptr);

		// Create entry node
		UK2Node_FunctionEntry* EntryNode = nullptr;
		
		// Create entry node - use the API that exists in UE 5.5
		EntryNode = NewObject<UK2Node_FunctionEntry>(FuncGraph);
		FuncGraph->AddNode(EntryNode, false, false);
		EntryNode->NodePosX = 0;
		EntryNode->NodePosY = 0;
		EntryNode->FunctionReference.SetExternalMember(FName(*FunctionName), WidgetBlueprint->GeneratedClass);
		EntryNode->AllocateDefaultPins();

		// Create get variable node
		UK2Node_VariableGet* GetVarNode = NewObject<UK2Node_VariableGet>(FuncGraph);
		GetVarNode->VariableReference.SetSelfMember(FName(*BindingName));
		FuncGraph->AddNode(GetVarNode, false, false);
		GetVarNode->NodePosX = 200;
		GetVarNode->NodePosY = 0;
		GetVarNode->AllocateDefaultPins();

		// Connect nodes
		UEdGraphPin* EntryThenPin = EntryNode->FindPin(UEdGraphSchema_K2::PN_Then);
		UEdGraphPin* GetVarOutPin = GetVarNode->FindPin(UEdGraphSchema_K2::PN_ReturnValue);
		if (EntryThenPin && GetVarOutPin)
		{
			EntryThenPin->MakeLinkTo(GetVarOutPin);
		}
	}

	// Mark dirty and compile (the user can save from the editor)
	WidgetBlueprint->MarkPackageDirty();
	FKismetEditorUtilities::CompileBlueprint(WidgetBlueprint);

	Response->SetBoolField(TEXT("success"), true);
	Response->SetStringField(TEXT("binding_name"), BindingName);
	return Response;
} 
TSharedPtr<FJsonObject> FUnrealMCPUMGCommands::HandleAddWidgetToWidget(const TSharedPtr<FJsonObject>& Params)
{
	// Widget blueprint — resolved in any folder, from whichever name key the caller sent
	FString FindError;
	UWidgetBlueprint* WidgetBlueprint = ResolveWidgetBlueprint(Params, FindError);
	if (!WidgetBlueprint)
	{
		return FUnrealMCPCommonUtils::CreateErrorResponse(FindError);
	}

	// Yeni eleman adi
	FString ElementName;
	if (!GetStringFromAnyKey(Params, { TEXT("element_name"), TEXT("child_name"), TEXT("component_name") }, ElementName))
	{
		return FUnrealMCPCommonUtils::CreateErrorResponse(TEXT("Missing 'element_name' parameter"));
	}

	// Widget turu — any UWidget subclass by name (Image, VerticalBox, CheckBox, Slider, ProgressBar, ...)
	FString WidgetType;
	if (!GetStringFromAnyKey(Params, { TEXT("widget_type"), TEXT("element_type"), TEXT("widget_class") }, WidgetType))
	{
		return FUnrealMCPCommonUtils::CreateErrorResponse(TEXT("Missing 'widget_type' parameter"));
	}

	UClass* WidgetClass = ResolveWidgetClass(WidgetType, UWidget::StaticClass());
	if (!WidgetClass)
	{
		return FUnrealMCPCommonUtils::CreateErrorResponse(FString::Printf(
			TEXT("Widget type '%s' not found or is not a UWidget subclass"), *WidgetType));
	}
	if (WidgetClass->HasAnyClassFlags(CLASS_Abstract))
	{
		return FUnrealMCPCommonUtils::CreateErrorResponse(FString::Printf(TEXT("Widget type '%s' is abstract"), *WidgetType));
	}

	UWidget* NewWidget = WidgetBlueprint->WidgetTree->ConstructWidget<UWidget>(WidgetClass, *ElementName);
	if (!NewWidget)
	{
		return FUnrealMCPCommonUtils::CreateErrorResponse(FString::Printf(TEXT("Failed to construct widget of type '%s'"), *WidgetType));
	}

	// Ebeveyn panele yerlestir — root canvas by default, or a named panel via 'parent_name'
	FString ParentName;
	Params->TryGetStringField(TEXT("parent_name"), ParentName);
	FString PlaceError;
	if (!PlaceWidgetInParent(WidgetBlueprint, NewWidget, ParentName, Params, PlaceError))
	{
		return FUnrealMCPCommonUtils::CreateErrorResponse(PlaceError);
	}

	// Ilk ozellikler — optional property bag applied on creation
	const TSharedPtr<FJsonObject>* PropsObj;
	if (Params->TryGetObjectField(TEXT("properties"), PropsObj))
	{
		for (const TPair<FString, TSharedPtr<FJsonValue>>& Prop : (*PropsObj)->Values)
		{
			FString PropError;
			FUnrealMCPCommonUtils::SetObjectProperty(NewWidget, Prop.Key, Prop.Value, PropError);
		}
	}

	WidgetBlueprint->MarkPackageDirty();
	FKismetEditorUtilities::CompileBlueprint(WidgetBlueprint);

	TSharedPtr<FJsonObject> ResultObj = MakeShared<FJsonObject>();
	ResultObj->SetBoolField(TEXT("success"), true);
	ResultObj->SetStringField(TEXT("element_name"), ElementName);
	ResultObj->SetStringField(TEXT("widget_type"), WidgetClass->GetName());
	ResultObj->SetStringField(TEXT("parent"), ParentName.IsEmpty() ? TEXT("(root)") : ParentName);
	return ResultObj;
}

TSharedPtr<FJsonObject> FUnrealMCPUMGCommands::HandleSetWidgetProperty(const TSharedPtr<FJsonObject>& Params)
{
	// Widget blueprint — resolved in any folder, from whichever name key the caller sent
	FString FindError;
	UWidgetBlueprint* WidgetBlueprint = ResolveWidgetBlueprint(Params, FindError);
	if (!WidgetBlueprint)
	{
		return FUnrealMCPCommonUtils::CreateErrorResponse(FindError);
	}

	FString ElementName;
	if (!GetStringFromAnyKey(Params, { TEXT("element_name"), TEXT("widget_component_name"), TEXT("component_name") }, ElementName))
	{
		return FUnrealMCPCommonUtils::CreateErrorResponse(TEXT("Missing 'element_name' parameter"));
	}

	FString PropertyName;
	if (!Params->TryGetStringField(TEXT("property_name"), PropertyName))
	{
		return FUnrealMCPCommonUtils::CreateErrorResponse(TEXT("Missing 'property_name' parameter"));
	}

	if (!Params->HasField(TEXT("property_value")))
	{
		return FUnrealMCPCommonUtils::CreateErrorResponse(TEXT("Missing 'property_value' parameter"));
	}

	UWidget* Widget = WidgetBlueprint->WidgetTree->FindWidget(FName(*ElementName));
	if (!Widget)
	{
		return FUnrealMCPCommonUtils::CreateErrorResponse(FString::Printf(TEXT("Widget '%s' not found in the tree"), *ElementName));
	}

	FString PropError;
	if (!FUnrealMCPCommonUtils::SetObjectProperty(Widget, PropertyName, Params->Values.FindRef(TEXT("property_value")), PropError))
	{
		return FUnrealMCPCommonUtils::CreateErrorResponse(PropError);
	}

	WidgetBlueprint->MarkPackageDirty();
	FKismetEditorUtilities::CompileBlueprint(WidgetBlueprint);

	TSharedPtr<FJsonObject> ResultObj = MakeShared<FJsonObject>();
	ResultObj->SetBoolField(TEXT("success"), true);
	ResultObj->SetStringField(TEXT("element_name"), ElementName);
	ResultObj->SetStringField(TEXT("property"), PropertyName);
	return ResultObj;
}
