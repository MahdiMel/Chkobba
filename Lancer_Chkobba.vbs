' Lance Chkobba.bat SANS fenetre noire. Double-clic (ou via le raccourci Bureau cree par Installer_raccourci.vbs).
Option Explicit
Dim sh, fso, root
Set sh = CreateObject("WScript.Shell")
Set fso = CreateObject("Scripting.FileSystemObject")
root = fso.GetParentFolderName(WScript.ScriptFullName)

If Not fso.FileExists(root & "\bin\Release\chkobba_server.exe") Then
    MsgBox "Le jeu n'est pas encore compile." & vbCrLf & vbCrLf & _
           "1) Ouvrez Chkobba.cbp avec Code::Blocks" & vbCrLf & _
           "2) Choisissez la cible ""Serveur""" & vbCrLf & _
           "3) Menu Build > Build (Ctrl+F9)" & vbCrLf & vbCrLf & _
           "Details : LISEZMOI-WINDOWS.txt", vbExclamation, "Chkobba"
    WScript.Quit 1
End If

sh.CurrentDirectory = root
sh.Run Chr(34) & root & "\Chkobba.bat" & Chr(34), 0, False
