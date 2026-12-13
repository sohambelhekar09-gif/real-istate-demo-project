#include "ResidenceAssets.h"
#include "MyProject/ResidenceDirector.h"
#include "Engine/Blueprint.h"
#include "EdGraph/EdGraph.h"
#include "EdGraphSchema_K2.h"
#include "K2Node_Event.h"
#include "K2Node_CallFunction.h"
#include "K2Node_SwitchName.h"
#include "Kismet2/BlueprintEditorUtils.h"
#include "Kismet2/KismetEditorUtilities.h"

namespace Residence
{
UClass* MakeBlueprint()
{
    const FString Name = TEXT("BP_Apartment");
    UClass* Parent = AResidenceDirector::StaticClass();
    UBlueprint* BP = FKismetEditorUtilities::CreateBlueprint(
        Parent, Package(Name), FName(*Name), BPTYPE_Normal);
    if (!BP)
        UE_LOG(LogTemp, Fatal, TEXT("Could not create BP_Apartment"));

    UEdGraph* Graph = FBlueprintEditorUtils::FindEventGraph(BP);
    if (!Graph)
    {
        Graph = FBlueprintEditorUtils::CreateNewGraph(BP, UEdGraphSchema_K2::GN_EventGraph,
            UEdGraph::StaticClass(), UEdGraphSchema_K2::StaticClass());
        FBlueprintEditorUtils::AddUbergraphPage(BP, Graph);
    }
    // Remove the disabled placeholder events supplied with a fresh Actor graph.
    const auto InitialNodes = Graph->Nodes;
    for (UEdGraphNode* Node : InitialNodes)
        if (Node && Node->IsA<UK2Node_Event>())
            Graph->RemoveNode(Node);

    FGraphNodeCreator<UK2Node_Event> EventBuilder(*Graph);
    UK2Node_Event* Request = EventBuilder.CreateNode(false);
    Request->EventReference.SetExternalMember(GET_FUNCTION_NAME_CHECKED(AResidenceDirector, Request), Parent);
    Request->bOverrideFunction = true;
    Request->SetPosition(FVector2f(-448, 0));
    EventBuilder.Finalize();

    // A single editor-visible switch serves both desktop and headset input.
    struct FRoute
    {
        FName Function;
        TArray<FName> Cases;
    };
    const FRoute Routes[] = {
        {GET_FUNCTION_NAME_CHECKED(AResidenceDirector, UseNearest), {TEXT("Use")}},
        {GET_FUNCTION_NAME_CHECKED(AResidenceDirector, ChangeFinish), {TEXT("Floor"), TEXT("Wall"), TEXT("Sofa")}},
        {GET_FUNCTION_NAME_CHECKED(AResidenceDirector, AdjustLighting), {TEXT("Lights"), TEXT("Up"), TEXT("Down")}},
        {GET_FUNCTION_NAME_CHECKED(AResidenceDirector, TourOptions), {TEXT("Preset"), TEXT("Reset"), TEXT("Guide")}},
    };
    FGraphNodeCreator<UK2Node_SwitchName> SwitchBuilder(*Graph);
    UK2Node_SwitchName* Dispatch = SwitchBuilder.CreateNode(false);
    Dispatch->SetPosition(FVector2f(-144, 0));
    for (const FRoute& Route : Routes)
        Dispatch->PinNames.Append(Route.Cases);
    SwitchBuilder.Finalize();

    const auto Link = [Graph](UEdGraphPin* From, UEdGraphPin* To)
    {
        if (!Graph->GetSchema()->TryCreateConnection(From, To))
            UE_LOG(LogTemp, Fatal, TEXT("BP_Apartment could not connect %s to %s"),
                *From->PinName.ToString(), *To->PinName.ToString());
    };
    UEdGraphPin* Action = Request->FindPinChecked(TEXT("Action"), EGPD_Output);
    Link(Request->FindPinChecked(UEdGraphSchema_K2::PN_Then),
         Dispatch->FindPinChecked(UEdGraphSchema_K2::PN_Execute));
    Link(Action, Dispatch->GetSelectionPin());

    float Y = -112;
    for (const FRoute& Route : Routes)
    {
        FGraphNodeCreator<UK2Node_CallFunction> CallBuilder(*Graph);
        UK2Node_CallFunction* Call = CallBuilder.CreateNode(false);
        Call->SetFromFunction(Parent->FindFunctionByName(Route.Function));
        Call->SetPosition(FVector2f(288, Y));
        CallBuilder.Finalize();
        UEdGraphPin* Execute = Call->FindPinChecked(UEdGraphSchema_K2::PN_Execute);
        for (FName Case : Route.Cases)
            Link(Dispatch->FindPinChecked(Case, EGPD_Output), Execute);
        if (Route.Function != GET_FUNCTION_NAME_CHECKED(AResidenceDirector, UseNearest))
            Link(Action, Call->FindPinChecked(TEXT("Action"), EGPD_Input));
        Y += 160;
    }

    FBlueprintEditorUtils::MarkBlueprintAsStructurallyModified(BP);
    FKismetEditorUtilities::CompileBlueprint(BP);
    if (BP->Status == BS_Error || !BP->GeneratedClass)
        UE_LOG(LogTemp, Fatal, TEXT("BP_Apartment failed to compile"));
    Save(BP);
    return BP->GeneratedClass;
}
}
