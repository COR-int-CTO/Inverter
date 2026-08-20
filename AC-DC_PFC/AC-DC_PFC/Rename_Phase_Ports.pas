{..............................................................................}
{ Summary   Rename duplicate ports and power objects across Phase B and C      }
{           in Altium Designer schematic (AC-DC_PFC.SchDoc)                   }
{..............................................................................}
Procedure RenamePhasePorts;
Var
    CurrentSheet : ISch_Document;
    Iterator     : ISch_Iterator;
    SchObj       : ISch_BasicContainer;
    PortObj      : ISch_Port;
    PowerObj     : ISch_PowerObject;
    UpdateCount  : Integer;
    ObjName      : String;
    NewName      : String;
    X_Mil, Y_Mil : Double;
    ReportStr    : String;
Begin
    CurrentSheet := SchServer.GetCurrentSchDocument;
    If CurrentSheet = Nil Then
    Begin
        ShowMessage('Please open and focus the schematic document AC-DC_PFC.SchDoc before running this script.');
        Exit;
    End;

    UpdateCount := 0;
    ReportStr := '';

    SchServer.ProcessControl.PreProcess(CurrentSheet, Nil);

    Try
        Iterator := CurrentSheet.SchIterator_Create;
        Iterator.AddFilter_ObjectSet(MkSet(ePort, ePowerObject, eNetLabel));

        SchObj := Iterator.FirstSchObject;
        While SchObj <> Nil Do
        Begin
            NewName := '';
            X_Mil := CoordToMils(SchObj.Location.X);
            Y_Mil := CoordToMils(SchObj.Location.Y);

            // 1. Ports (ePort)
            If SchObj.ObjectId = ePort Then
            Begin
                PortObj := SchObj;
                ObjName := PortObj.Name;

                // Phase B Voltage Sensing (Y: 900..1800, X < 2000)
                If (Y_Mil >= 850) And (Y_Mil < 1800) And (X_Mil < 2000) Then
                Begin
                    If ObjName = 'OUT_P_A' Then NewName := 'OUT_P_B'
                    Else If ObjName = 'OUT_N_A' Then NewName := 'OUT_N_B'
                    Else If ObjName = 'VDD_BIAS_A' Then NewName := 'VDD_BIAS_B'
                    Else If ObjName = 'V_SENS_A' Then NewName := 'V_SENS_B'
                    Else If ObjName = 'ZVD_A' Then NewName := 'ZVD_B';
                End
                // Phase C Voltage Sensing (Y: 1800..2850, X < 2000)
                Else If (Y_Mil >= 1800) And (Y_Mil < 2850) And (X_Mil < 2000) Then
                Begin
                    If ObjName = 'OUT_P_A' Then NewName := 'OUT_P_C'
                    Else If ObjName = 'OUT_N_A' Then NewName := 'OUT_N_C'
                    Else If ObjName = 'VDD_BIAS_A' Then NewName := 'VDD_BIAS_C'
                    Else If ObjName = 'V_SENS_A' Then NewName := 'V_SENS_C'
                    Else If ObjName = 'ZVD_A' Then NewName := 'ZVD_C';
                End
                // Driver 3 (Phase 2 Upper: Y: 3550..4150, X > 4500)
                Else If (Y_Mil >= 3550) And (Y_Mil < 4150) And (X_Mil > 4500) Then
                Begin
                    If ObjName = 'GATE_1_1' Then NewName := 'GATE_2_1_1'
                    Else If ObjName = 'GATE_1_2' Then NewName := 'GATE_2_1_2'
                    Else If ObjName = 'SOURSE_1' Then NewName := 'SOURSE_2_1'
                    Else If ObjName = 'PWM_1_1' Then NewName := 'PWM_2_1'
                    Else If ObjName = 'DESAT_1_1' Then NewName := 'DESAT_2_1';
                End
                // Driver 4 (Phase 2 Lower: Y: 2950..3550, X > 4500)
                Else If (Y_Mil >= 2950) And (Y_Mil < 3550) And (X_Mil > 4500) Then
                Begin
                    If ObjName = 'GATE_1_1' Then NewName := 'GATE_2_2_1'
                    Else If ObjName = 'GATE_1_2' Then NewName := 'GATE_2_2_2'
                    Else If ObjName = 'SOURSE_1' Then NewName := 'SOURSE_2_2'
                    Else If ObjName = 'PWM_1_2' Then NewName := 'PWM_2_2'
                    Else If ObjName = 'DESAT_1_2' Then NewName := 'DESAT_2_2';
                End
                // Driver 5 (Phase 3 Upper: Y: 2300..2950, X > 4500)
                Else If (Y_Mil >= 2300) And (Y_Mil < 2950) And (X_Mil > 4500) Then
                Begin
                    If ObjName = 'GATE_1_1' Then NewName := 'GATE_3_1_1'
                    Else If ObjName = 'GATE_1_2' Then NewName := 'GATE_3_1_2'
                    Else If ObjName = 'SOURSE_1' Then NewName := 'SOURSE_3_1'
                    Else If ObjName = 'PWM_1_1' Then NewName := 'PWM_3_1'
                    Else If ObjName = 'DESAT_1_1' Then NewName := 'DESAT_3_1';
                End
                // Driver 6 (Phase 3 Lower: Y: 1650..2300, X > 4500)
                Else If (Y_Mil >= 1650) And (Y_Mil < 2300) And (X_Mil > 4500) Then
                Begin
                    If ObjName = 'GATE_1_1' Then NewName := 'GATE_3_2_1'
                    Else If ObjName = 'GATE_1_2' Then NewName := 'GATE_3_2_2'
                    Else If ObjName = 'SOURSE_1' Then NewName := 'SOURSE_3_2'
                    Else If ObjName = 'PWM_1_2' Then NewName := 'PWM_3_2'
                    Else If ObjName = 'DESAT_1_2' Then NewName := 'DESAT_3_2';
                End;

                If NewName <> '' Then
                Begin
                    PortObj.Name := NewName;
                    PortObj.Text := NewName;
                    PortObj.GraphicallyInvalidate;
                    Inc(UpdateCount);
                    ReportStr := ReportStr + 'Port: ' + ObjName + ' -> ' + NewName + ' at (' + FloatToStr(X_Mil) + ', ' + FloatToStr(Y_Mil) + ')' + #13#10;
                End;
            End
            // 2. Power Objects (ePowerObject)
            Else If SchObj.ObjectId = ePowerObject Then
            Begin
                PowerObj := SchObj;
                ObjName := PowerObj.Text;

                // Phase B Power Ports
                If (Y_Mil >= 850) And (Y_Mil < 1800) And (X_Mil < 2000) Then
                Begin
                    If ObjName = 'PH_A' Then NewName := 'PH_B'
                    Else If ObjName = '+3V3_REF_A' Then NewName := '+3V3_REF_B';
                End
                // Phase C Power Ports
                Else If (Y_Mil >= 1800) And (Y_Mil < 2850) And (X_Mil < 2000) Then
                Begin
                    If ObjName = 'PH_A' Then NewName := 'PH_C'
                    Else If ObjName = '+3V3_REF_A' Then NewName := '+3V3_REF_C';
                End;

                If NewName <> '' Then
                Begin
                    PowerObj.Text := NewName;
                    PowerObj.GraphicallyInvalidate;
                    Inc(UpdateCount);
                    ReportStr := ReportStr + 'Power: ' + ObjName + ' -> ' + NewName + ' at (' + FloatToStr(X_Mil) + ', ' + FloatToStr(Y_Mil) + ')' + #13#10;
                End;
            End;

            SchObj := Iterator.NextSchObject;
        End;
        CurrentSheet.SchIterator_Destroy(Iterator);

    Finally
        SchServer.ProcessControl.PostProcess(CurrentSheet, Nil);
    End;

    CurrentSheet.GraphicallyInvalidate;
    ResetParameters;
    AddStringParameter('Action', 'All');
    RunProcess('Sch:Zoom');

    ShowMessage('Phase Port Renaming Complete!' + #13#10 +
             'Total objects updated: ' + IntToStr(UpdateCount) + #13#10#13#10 +
             'Summary of changes:' + #13#10 + ReportStr);
End;
