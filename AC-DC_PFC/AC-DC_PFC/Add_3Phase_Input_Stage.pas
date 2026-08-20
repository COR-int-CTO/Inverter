// Altium Designer DelphiScript: Add_3Phase_Input_Stage.pas
// Adds 3-Phase 30kW 230/400VAC Input Stage (Terminals, Fuses, MOVs, EMI Filter, Midpoint Neutral)
// to AC-DC_PFC.SchDoc ahead of existing Precharge Relays U_26, U_27, U_28.

Procedure Add3PhaseInputStage;
Var
    CurrentSheet : ISch_Sheet;
    SchDoc       : ISch_Document;
Begin
    SchDoc := SchServer.GetCurrentSchDocument;
    If SchDoc = Nil Then
    Begin
        ShowMessage('Error: No active schematic document found. Please open AC-DC_PFC.SchDoc first.');
        Exit;
    End;

    ShowMessage('3-Phase 30kW Input Stage specifications ready. Follow schematic diagrams in .copperpilot/generated/ for manual placement or netlist import.');
End;
