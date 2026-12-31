# writes the WiX source for the MSI
import os,sys,uuid
from xml.sax.saxutils import quoteattr as q
root,out=sys.argv[1:3]; n=[0]; comps=[]
def ident(p): n[0]+=1; return f'{p}{n[0]}'
def walk(d,ind):
    s=''; files=[]
    for e in sorted(os.listdir(d)):
        p=os.path.join(d,e)
        if os.path.isdir(p): s+=f'{ind}<Directory Id="{ident("D")}" Name={q(e)}>\n{walk(p,ind+" ")}{ind}</Directory>\n'
        else: files.append(p)
    for p in files:
        c=ident('C'); comps.append(c); g=uuid.uuid5(uuid.UUID('9f0e7a52-6d5b-4b8e-8a3c-ca4d111e0002'),os.path.relpath(p,root).replace('\\','/'))
        s+=f'{ind}<Component Id="{c}" Guid="{g}" Win64="yes"><File Id="{ident("F")}" KeyPath="yes" Source={q(os.path.abspath(p))}/></Component>\n'
    return s
v=walk(os.path.join(root,'vst3'),'     '); l=walk(os.path.join(root,'docs'),'     ')
open(out,'w').write(f'''<?xml version="1.0" encoding="UTF-8"?>
<Wix xmlns="http://schemas.microsoft.com/wix/2006/wi">
<Product Id="*" Name="Candilix Effects" Language="1033" Version="1.0.0" Manufacturer="Candilix" UpgradeCode="B2C4D9B0-5A51-4E0B-9C55-CA4D111E0003">
 <Package InstallerVersion="500" Compressed="yes" InstallScope="perMachine" Platform="x64" Description="29 free Candilix audio effects"/>
 <MajorUpgrade AllowSameVersionUpgrades="yes" DowngradeErrorMessage="A newer version of Candilix Effects is already installed."/>
 <MediaTemplate EmbedCab="yes" CompressionLevel="high"/>
 <Icon Id="ico" SourceFile="logo.ico"/><Property Id="ARPPRODUCTICON" Value="ico"/><Property Id="ARPURLINFOABOUT" Value="https://candilix.co.uk"/>
 <WixVariable Id="WixUILicenseRtf" Value="licence.rtf"/><WixVariable Id="WixUIDialogBmp" Value="dialog.bmp"/><WixVariable Id="WixUIBannerBmp" Value="banner.bmp"/>
 <UIRef Id="WixUI_Minimal"/>
 <Directory Id="TARGETDIR" Name="SourceDir">
  <Directory Id="CommonFiles64Folder"><Directory Id="V3" Name="VST3"><Directory Id="CV" Name="Candilix Effects">
{v}  </Directory></Directory></Directory>
  <Directory Id="ProgramFiles64Folder"><Directory Id="PD" Name="Candilix Effects">
{l}  </Directory></Directory>
 </Directory>
 <Feature Id="Main" Title="Candilix Effects" Level="1">{"".join(f'<ComponentRef Id="{c}"/>' for c in comps)}</Feature>
</Product></Wix>''')
