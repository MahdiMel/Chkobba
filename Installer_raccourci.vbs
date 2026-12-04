' Cree le raccourci "Chkobba" (avec son icone) sur le Bureau. A lancer une seule fois (double-clic).
Option Explicit
Dim sh, fso, root, lnk
Set sh = CreateObject("WScript.Shell")
Set fso = CreateObject("Scripting.FileSystemObject")
root = fso.GetParentFolderName(WScript.ScriptFullName)

Set lnk = sh.CreateShortcut(sh.SpecialFolders("Desktop") & "\Chkobba.lnk")
lnk.TargetPath = sh.ExpandEnvironmentStrings("%SystemRoot%") & "\System32\wscript.exe"
lnk.Arguments = Chr(34) & root & "\Lancer_Chkobba.vbs" & Chr(34)
lnk.WorkingDirectory = root
lnk.IconLocation = root & "\chkobba.ico"
lnk.Description = "Chkobba"
lnk.Save

MsgBox "Le raccourci ""Chkobba"" a ete cree sur votre Bureau." & vbCrLf & "Double-cliquez dessus pour jouer.", vbInformation, "Chkobba"
