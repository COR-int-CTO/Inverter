{==============================================================================}
{ Altium Designer DelphiScript: 3-Phase 30kW EMI Filter & Input Generator       }
{ Project: AC-DC_PFC.PrjPcb | Target Sheet: AC-DC_PFC.SchDoc                   }
{ Ratings: 3-Phase 230/400VAC, 30kW, Inom = 43.5A, Ipeak = 68.3A               }
{==============================================================================}

{ --- 1. Helper: Add Power Object (GND, BAR, etc.) --- }
Procedure AddPwr(Sheet : ISch_Document; X_Mils, Y_Mils : Double; NetName : String; Style : TPowerObjectStyle; Orient : TRotationBy90);
Var
    Pwr : ISch_PowerObject;
    Loc : TLocation;
Begin
    If Sheet = Nil Then Exit;
    Pwr := SchServer.CreateSchObject(ePowerObject, eCreate_Default);
    If Pwr = Nil Then Exit;
    Loc.X := MilsToCoord(X_Mils);
    Loc.Y := MilsToCoord(Y_Mils);
    Pwr.Location := Loc;
    Pwr.Text := NetName;
    Pwr.Style := Style;
    Pwr.Orientation := Orient;
    Pwr.ShowNetName := True;
    Sheet.AddSchObject(Pwr);
    SchServer.RobotManager.SendMessage(Sheet.I_ObjectAddress, c_BroadCast, c_MessageAdd, Pwr.I_ObjectAddress);
End;

{ --- 2. Helper: Add Net Label --- }
Procedure AddLbl(Sheet : ISch_Document; X_Mils, Y_Mils : Double; LabelText : String; Orient : TRotationBy90);
Var
    Lbl : ISch_NetLabel;
    Loc : TLocation;
Begin
    If Sheet = Nil Then Exit;
    Lbl := SchServer.CreateSchObject(eNetLabel, eCreate_Default);
    If Lbl = Nil Then Exit;
    Loc.X := MilsToCoord(X_Mils);
    Loc.Y := MilsToCoord(Y_Mils);
    Lbl.Location := Loc;
    Lbl.Text := LabelText;
    Lbl.Orientation := Orient;
    Sheet.AddSchObject(Lbl);
    SchServer.RobotManager.SendMessage(Sheet.I_ObjectAddress, c_BroadCast, c_MessageAdd, Lbl.I_ObjectAddress);
End;

{ --- 3. Helper: Add Schematic Port --- }
Procedure AddPrt(Sheet : ISch_Document; X_Mils, Y_Mils : Double; PortName : String; Width_Mils : Double; IO : TPortIO; Style : TPortStyle);
Var
    Prt : ISch_Port;
    Loc : TLocation;
Begin
    If Sheet = Nil Then Exit;
    Prt := SchServer.CreateSchObject(ePort, eCreate_Default);
    If Prt = Nil Then Exit;
    Loc.X := MilsToCoord(X_Mils);
    Loc.Y := MilsToCoord(Y_Mils);
    Prt.Location := Loc;
    Prt.Name := PortName;
    Prt.Style := Style;
    Prt.IOType := IO;
    Prt.Width := MilsToCoord(Width_Mils);
    Prt.Alignment := eTextCenter;
    Sheet.AddSchObject(Prt);
    SchServer.RobotManager.SendMessage(Sheet.I_ObjectAddress, c_BroadCast, c_MessageAdd, Prt.I_ObjectAddress);
End;

{ --- 4. Helper: Add 2-point Wire Segment --- }
Procedure AddWire2(Sheet : ISch_Document; X1_Mils, Y1_Mils, X2_Mils, Y2_Mils : Double);
Var
    Wire : ISch_Wire;
    Pt1, Pt2 : TLocation;
Begin
    If Sheet = Nil Then Exit;
    Wire := SchServer.CreateSchObject(eWire, eCreate_Default);
    If Wire = Nil Then Exit;
    Pt1.X := MilsToCoord(X1_Mils);
    Pt1.Y := MilsToCoord(Y1_Mils);
    Pt2.X := MilsToCoord(X2_Mils);
    Pt2.Y := MilsToCoord(Y2_Mils);
    Wire.Location := Pt1;
    Wire.SetState_VertexCount(2);
    Wire.SetState_Vertex(1, Pt1);
    Wire.SetState_Vertex(2, Pt2);
    Wire.LineWidth := eSmall;
    Sheet.AddSchObject(Wire);
    SchServer.RobotManager.SendMessage(Sheet.I_ObjectAddress, c_BroadCast, c_MessageAdd, Wire.I_ObjectAddress);
End;

{ --- 5. Helper: Add Junction Dot --- }
Procedure AddJunc(Sheet : ISch_Document; X_Mils, Y_Mils : Double);
Var
    Junc : ISch_Junction;
    Loc : TLocation;
Begin
    If Sheet = Nil Then Exit;
    Junc := SchServer.CreateSchObject(eJunction, eCreate_Default);
    If Junc = Nil Then Exit;
    Loc.X := MilsToCoord(X_Mils);
    Loc.Y := MilsToCoord(Y_Mils);
    Junc.Location := Loc;
    Junc.Size := eSmall;
    Sheet.AddSchObject(Junc);
    SchServer.RobotManager.SendMessage(Sheet.I_ObjectAddress, c_BroadCast, c_MessageAdd, Junc.I_ObjectAddress);
End;

{ --- 6. Helper: Add Text Annotation --- }
Procedure AddTxt(Sheet : ISch_Document; X_Mils, Y_Mils : Double; Content : String);
Var
    Anno : ISch_Annotation;
    Loc : TLocation;
Begin
    If Sheet = Nil Then Exit;

    Anno := SchServer.CreateSchObject(eAnnotation, eCreate_Default);
    If Anno = Nil Then Exit;
    Loc.X := MilsToCoord(X_Mils);
    Loc.Y := MilsToCoord(Y_Mils);
    Anno.Location := Loc;
    Anno.Text := Content;
    Sheet.AddSchObject(Anno);
    SchServer.RobotManager.SendMessage(Sheet.I_ObjectAddress, c_BroadCast, c_MessageAdd, Anno.I_ObjectAddress);
End;

{ --- 7. Helper: Place 2-Pin Passive Component --- }
Procedure PlacePassive2Pin(Sheet : ISch_Document; X_Mils, Y_Mils : Double; Des, Comm, LibRef, Footprint : String; Orient : TRotationBy90; Pin1Net, Pin2Net : String);
Var
    Comp : ISch_Component;
    Pin1, Pin2 : ISch_Pin;
    Loc : TLocation;
    PinLoc1, PinLoc2 : TLocation;
Begin
    If Sheet = Nil Then Exit;
    Comp := SchServer.CreateSchObject(eSchComponent, eCreate_Default);
    If Comp = Nil Then Exit;
    Loc.X := MilsToCoord(X_Mils);
    Loc.Y := MilsToCoord(Y_Mils);
    Comp.Location := Loc;
    Comp.Designator.Text := Des;
    Comp.Comment.Text := Comm;
    Comp.LibReference := LibRef;
    Comp.Orientation := Orient;
    
    { Pin 1 }
    Pin1 := SchServer.CreateSchObject(ePin, eCreate_Default);
    Pin1.Designator := '1';
    Pin1.Name := '1';
    Pin1.ShowName := False;
    Pin1.ShowDesignator := False;
    Pin1.Electrical := eElectricPassive;
    Pin1.PinLength := MilsToCoord(100);
    PinLoc1.X := MilsToCoord(X_Mils);
    PinLoc1.Y := MilsToCoord(Y_Mils + 100);
    Pin1.Location := PinLoc1;
    Pin1.Orientation := eRotate270;
    Comp.AddSchObject(Pin1);

    { Pin 2 }
    Pin2 := SchServer.CreateSchObject(ePin, eCreate_Default);
    Pin2.Designator := '2';
    Pin2.Name := '2';
    Pin2.ShowName := False;
    Pin2.ShowDesignator := False;
    Pin2.Electrical := eElectricPassive;
    Pin2.PinLength := MilsToCoord(100);
    PinLoc2.X := MilsToCoord(X_Mils);
    PinLoc2.Y := MilsToCoord(Y_Mils - 100);
    Pin2.Location := PinLoc2;
    Pin2.Orientation := eRotate90;
    Comp.AddSchObject(Pin2);

    Sheet.AddSchObject(Comp);
    SchServer.RobotManager.SendMessage(Sheet.I_ObjectAddress, c_BroadCast, c_MessageAdd, Comp.I_ObjectAddress);

    { Optional Net Labels on pin tips }
    If Pin1Net <> '' Then AddLbl(Sheet, X_Mils, Y_Mils + 100, Pin1Net, eRotate0);
    If Pin2Net <> '' Then AddLbl(Sheet, X_Mils, Y_Mils - 100, Pin2Net, eRotate0);
End;

{ --- 8. Helper: Place 4-Line Common Mode Choke --- }
Procedure PlaceCMC4Line(Sheet : ISch_Document; X_Mils, Y_Mils : Double; Des, Comm : String);
Var
    Comp : ISch_Component;
    P1, P2 : ISch_Pin;
    Loc, pLoc : TLocation;
    i : Integer;
Begin
    If Sheet = Nil Then Exit;
    Comp := SchServer.CreateSchObject(eSchComponent, eCreate_Default);
    If Comp = Nil Then Exit;
    Loc.X := MilsToCoord(X_Mils);
    Loc.Y := MilsToCoord(Y_Mils);
    Comp.Location := Loc;
    Comp.Designator.Text := Des;
    Comp.Comment.Text := Comm;
    Comp.LibReference := 'COMMON_MODE_CHOKE_4LINE';

    For i := 0 To 3 Do
    Begin
        { In Pin (Left) }
        pLoc.X := MilsToCoord(X_Mils - 150);
        pLoc.Y := MilsToCoord(Y_Mils + 150 - i * 100);
        P1 := SchServer.CreateSchObject(ePin, eCreate_Default);
        P1.Designator := IntToStr(i * 2 + 1);
        P1.Name := 'IN_' + IntToStr(i + 1);
        P1.ShowName := False;
        P1.Electrical := eElectricPassive;
        P1.PinLength := MilsToCoord(50);
        P1.Location := pLoc;
        P1.Orientation := eRotate0;
        Comp.AddSchObject(P1);

        { Out Pin (Right) }
        pLoc.X := MilsToCoord(X_Mils + 150);
        pLoc.Y := MilsToCoord(Y_Mils + 150 - i * 100);
        P2 := SchServer.CreateSchObject(ePin, eCreate_Default);
        P2.Designator := IntToStr(i * 2 + 2);
        P2.Name := 'OUT_' + IntToStr(i + 1);
        P2.ShowName := False;
        P2.Electrical := eElectricPassive;
        P2.PinLength := MilsToCoord(50);
        P2.Location := pLoc;
        P2.Orientation := eRotate180;
        Comp.AddSchObject(P2);
    End;

    Sheet.AddSchObject(Comp);
    SchServer.RobotManager.SendMessage(Sheet.I_ObjectAddress, c_BroadCast, c_MessageAdd, Comp.I_ObjectAddress);
End;

{ ============================================================================== }
{ MAIN PROCEDURE: Entry Point for Altium Designer Script Runner                 }
{ ============================================================================== }
Procedure Create3PhaseEMIFilter;
Var
    CurrentSheet : ISch_Document;
Begin
    CurrentSheet := SchServer.GetCurrentSchDocument;
    If CurrentSheet = Nil Then
    Begin
        ShowError('Please open and focus the schematic sheet (AC-DC_PFC.SchDoc) before running the script.');
        Exit;
    End;

    SchServer.ProcessControl.PreProcess(CurrentSheet, Nil);
    Try
        { SECTION 1: HEADER & DESCRIPTIVE TEXT }
        AddTxt(CurrentSheet, 2050, 4200, '3-PHASE 230/400VAC 30kW INPUT EMI FILTER & SURGE PROTECTION');
        AddTxt(CurrentSheet, 2050, 4170, 'Ratings: 30kW | 400VAC L-L / 230VAC L-N | Inom = 43.5A | Fsw = 40-100kHz');

        { SECTION 2: INPUT TERMINALS (L1_IN, L2_IN, L3_IN, N_IN, PE) }
        AddPrt(CurrentSheet, 2050, 3950, 'L1_IN', 80, ePortInput, ePortRightLeft);
        AddPrt(CurrentSheet, 2050, 3800, 'L2_IN', 80, ePortInput, ePortRightLeft);
        AddPrt(CurrentSheet, 2050, 3650, 'L3_IN', 80, ePortInput, ePortRightLeft);
        AddPrt(CurrentSheet, 2050, 3500, 'N_IN',  80, ePortInput, ePortRightLeft);
        AddPwr(CurrentSheet, 2050, 3350, 'PE', ePowerGnd, eRotate0);

        { SECTION 3: FUSES F1, F2, F3 (63A 690V aR) }
        PlacePassive2Pin(CurrentSheet, 2170, 3950, 'F1', '63A 690V aR', 'FUSE', '14x51mm', eRotate90, 'L1_IN', 'L1_PROT');
        PlacePassive2Pin(CurrentSheet, 2170, 3800, 'F2', '63A 690V aR', 'FUSE', '14x51mm', eRotate90, 'L2_IN', 'L2_PROT');
        PlacePassive2Pin(CurrentSheet, 2170, 3650, 'F3', '63A 690V aR', 'FUSE', '14x51mm', eRotate90, 'L3_IN', 'L3_PROT');

        { Wire connections from input ports to fuses }
        AddWire2(CurrentSheet, 2050, 3950, 2170, 3950);
        AddWire2(CurrentSheet, 2050, 3800, 2170, 3800);
        AddWire2(CurrentSheet, 2050, 3650, 2170, 3650);
        AddWire2(CurrentSheet, 2050, 3500, 2250, 3500);

        { SECTION 4: VARISTORS & GDT SURGE PROTECTION }
        PlacePassive2Pin(CurrentSheet, 2300, 3950, 'MOV1',  'S20K385', 'VARISTOR', 'RADIAL_20MM', eRotate0, 'L1_PROT', 'N_STAR_PROT');
        PlacePassive2Pin(CurrentSheet, 2300, 3800, 'MOV2',  'S20K385', 'VARISTOR', 'RADIAL_20MM', eRotate0, 'L2_PROT', 'N_STAR_PROT');
        PlacePassive2Pin(CurrentSheet, 2300, 3650, 'MOV3',  'S20K385', 'VARISTOR', 'RADIAL_20MM', eRotate0, 'L3_PROT', 'N_STAR_PROT');
        PlacePassive2Pin(CurrentSheet, 2300, 3500, 'MOV_N', 'S20K385', 'VARISTOR', 'RADIAL_20MM', eRotate0, 'N_IN',    'N_STAR_PROT');
        
        PlacePassive2Pin(CurrentSheet, 2300, 3350, 'GDT1', '600V 20kA', 'GDT', 'SMD_2POLE', eRotate0, 'N_STAR_PROT', 'PE');
        AddPwr(CurrentSheet, 2300, 3250, 'PE', ePowerGnd, eRotate0);
        AddWire2(CurrentSheet, 2300, 3250, 2300, 3350);

        { SECTION 5: DIFFERENTIAL MODE FILTER 1 (CX1 2.2uF + BLEEDERS) }
        PlacePassive2Pin(CurrentSheet, 2450, 3950, 'CX1_A', '2.2uF 305V X2', 'CAP-NON-POLAR', 'RAD_27.5MM', eRotate0, 'L1_PROT', 'N_IN');
        PlacePassive2Pin(CurrentSheet, 2450, 3800, 'CX1_B', '2.2uF 305V X2', 'CAP-NON-POLAR', 'RAD_27.5MM', eRotate0, 'L2_PROT', 'N_IN');
        PlacePassive2Pin(CurrentSheet, 2450, 3650, 'CX1_C', '2.2uF 305V X2', 'CAP-NON-POLAR', 'RAD_27.5MM', eRotate0, 'L3_PROT', 'N_IN');

        PlacePassive2Pin(CurrentSheet, 2530, 3950, 'R_BL1_A', '440K 1/2W', 'RES', '1206_SERIES', eRotate0, 'L1_PROT', 'N_IN');
        PlacePassive2Pin(CurrentSheet, 2530, 3800, 'R_BL1_B', '440K 1/2W', 'RES', '1206_SERIES', eRotate0, 'L2_PROT', 'N_IN');
        PlacePassive2Pin(CurrentSheet, 2530, 3650, 'R_BL1_C', '440K 1/2W', 'RES', '1206_SERIES', eRotate0, 'L3_PROT', 'N_IN');

        { SECTION 6: COMMON MODE CHOKE 4-LINE (L_CMC1 1.2mH 50A) }
        PlaceCMC4Line(CurrentSheet, 2700, 3750, 'L_CMC1', '1.2mH 50A (4-Line Nanocrystal)');
        
        AddWire2(CurrentSheet, 2170, 3950, 2550, 3950);
        AddWire2(CurrentSheet, 2170, 3800, 2550, 3800);
        AddWire2(CurrentSheet, 2170, 3650, 2550, 3650);
        AddWire2(CurrentSheet, 2050, 3500, 2550, 3500);

        AddLbl(CurrentSheet, 2550, 3900, 'L1_PROT', eRotate0);
        AddLbl(CurrentSheet, 2550, 3800, 'L2_PROT', eRotate0);
        AddLbl(CurrentSheet, 2550, 3700, 'L3_PROT', eRotate0);
        AddLbl(CurrentSheet, 2550, 3600, 'N_IN',    eRotate0);

        AddLbl(CurrentSheet, 2850, 3900, 'PH_A',  eRotate0);
        AddLbl(CurrentSheet, 2850, 3800, 'PH_B',  eRotate0);
        AddLbl(CurrentSheet, 2850, 3700, 'PH_C',  eRotate0);
        AddLbl(CurrentSheet, 2850, 3600, 'N_GND', eRotate0);

        { SECTION 7: DIFFERENTIAL MODE FILTER 2 (CX2 1.5uF + BLEEDERS) }
        PlacePassive2Pin(CurrentSheet, 2920, 3950, 'CX2_A', '1.5uF 305V X2', 'CAP-NON-POLAR', 'RAD_22.5MM', eRotate0, 'PH_A', 'N_GND');
        PlacePassive2Pin(CurrentSheet, 2920, 3800, 'CX2_B', '1.5uF 305V X2', 'CAP-NON-POLAR', 'RAD_22.5MM', eRotate0, 'PH_B', 'N_GND');
        PlacePassive2Pin(CurrentSheet, 2920, 3650, 'CX2_C', '1.5uF 305V X2', 'CAP-NON-POLAR', 'RAD_22.5MM', eRotate0, 'PH_C', 'N_GND');

        PlacePassive2Pin(CurrentSheet, 3000, 3950, 'R_BL2_A', '440K 1/2W', 'RES', '1206_SERIES', eRotate0, 'PH_A', 'N_GND');
        PlacePassive2Pin(CurrentSheet, 3000, 3800, 'R_BL2_B', '440K 1/2W', 'RES', '1206_SERIES', eRotate0, 'PH_B', 'N_GND');
        PlacePassive2Pin(CurrentSheet, 3000, 3650, 'R_BL2_C', '440K 1/2W', 'RES', '1206_SERIES', eRotate0, 'PH_C', 'N_GND');

        { SECTION 8: COMMON MODE Y2 FILTER (CY_A..CY_N TO PE) }
        PlacePassive2Pin(CurrentSheet, 3100, 3950, 'CY_A', '10nF 300V Y2', 'CAP-NON-POLAR', 'RAD_15MM', eRotate0, 'PH_A',  'PE');
        PlacePassive2Pin(CurrentSheet, 3100, 3800, 'CY_B', '10nF 300V Y2', 'CAP-NON-POLAR', 'RAD_15MM', eRotate0, 'PH_B',  'PE');
        PlacePassive2Pin(CurrentSheet, 3100, 3650, 'CY_C', '10nF 300V Y2', 'CAP-NON-POLAR', 'RAD_15MM', eRotate0, 'PH_C',  'PE');
        PlacePassive2Pin(CurrentSheet, 3100, 3500, 'CY_N', '10nF 300V Y2', 'CAP-NON-POLAR', 'RAD_15MM', eRotate0, 'N_GND', 'PE');

        AddPwr(CurrentSheet, 3100, 3350, 'PE', ePowerGnd, eRotate0);
        AddWire2(CurrentSheet, 3100, 3350, 3100, 3450);

        { SECTION 9: FILTER OUTPUT LINKAGES TO SYSTEM POWER NETS }
        AddPwr(CurrentSheet, 3200, 3950, 'PH_A',  ePowerBar, eRotate0);
        AddPwr(CurrentSheet, 3200, 3800, 'PH_B',  ePowerBar, eRotate0);
        AddPwr(CurrentSheet, 3200, 3650, 'PH_C',  ePowerBar, eRotate0);
        AddPwr(CurrentSheet, 3200, 3500, 'N_GND', ePowerBar, eRotate0);

        { Connect power to Precharge Relays U26, U27, U28 (Pin 1) }
        AddPwr(CurrentSheet, 3342, 4896, 'PH_A', ePowerBar, eRotate0);
        AddPwr(CurrentSheet, 3340, 4782, 'PH_B', ePowerBar, eRotate0);
        AddPwr(CurrentSheet, 3340, 4665, 'PH_C', ePowerBar, eRotate0);

    Finally
        SchServer.ProcessControl.PostProcess(CurrentSheet, Nil);
        CurrentSheet.GraphicallyInvalidate;
    End;

    ShowMessage('Success! 3-Phase 30kW EMI Filter created successfully in AC-DC_PFC.SchDoc.' + #13#10 +
                'Outputs connected to PH_A, PH_B, PH_C, N_GND and Relays U26-U28.');
End;
