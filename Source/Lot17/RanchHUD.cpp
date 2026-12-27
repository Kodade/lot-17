#include "TrackLoader.h"
#include "RanchWalker.h"
#include "LanaiSite.h"
#include "LakeviewSale.h"
#include "ShedDemolition.h"
#include "CanvasItem.h"
#include "Engine/Canvas.h"
#include "Engine/Font.h"
#include "Engine/Texture2D.h"
#include "Fonts/CompositeFont.h"
#include "GameFramework/PlayerController.h"
#include "Misc/Paths.h"
#include "UObject/ConstructorHelpers.h"
#include "../../Art/Brand/tokens/Lot17Palette.h"

ARanchHUD::ARanchHUD()
{
    for (const TCHAR* Name : {TEXT("Ribbon"),TEXT("Key"),TEXT("Panel"),TEXT("TapeEmpty"),TEXT("TapeFill"),
        TEXT("Loader"),TEXT("Bucket"),TEXT("Grade"),TEXT("Pour"),TEXT("PostBeam"),TEXT("Cut"),TEXT("Nailer"),
        TEXT("Crew"),TEXT("View"),TEXT("Lot"),TEXT("OnFoot"),TEXT("Demolish"),TEXT("Paint"),TEXT("Stage"),TEXT("Landscape"),
        TEXT("Dogs"),TEXT("Shade"),TEXT("Sold"),TEXT("Photo"),TEXT("Offer")})
    {
        ConstructorHelpers::FObjectFinder<UTexture2D> Asset(*FString::Printf(TEXT("/Game/Lot17/UI/T_UI_%s"),Name));
        Art.Add(Name,Asset.Object);
    }
}

void ARanchHUD::DrawHUD()
{
    Super::DrawHUD();
    if (!Canvas || !PlayerOwner) return;
    const auto* Machine = Cast<ATrackLoader>(PlayerOwner->GetPawn());
    if (Machine && Machine->Preview) return;
    if (!Faces)
    {
        Faces = NewObject<UFont>(this);
        Faces->FontCacheType = EFontCacheType::Runtime;
        auto Add = [&](FName Name,const TCHAR* File) {
            Faces->GetMutableInternalCompositeFont().DefaultTypeface.Fonts.Emplace(Name,FPaths::ProjectDir()/TEXT("Art/Brand/fonts")/File,
                EFontHinting::Default,EFontLoadingPolicy::LazyLoad);
        };
        Add("Bold",TEXT("Lot17-Archivo-Bold.ttf"));
        Add("Medium",TEXT("Lot17-Archivo-Medium.ttf"));
        Add("Readout",TEXT("Lot17-Archivo-CondensedBold.ttf"));
        Add("Display",TEXT("Lot17-Archivo-ExpandedBlack.ttf"));
        Add("Marker",TEXT("CaveatBrush-Regular.ttf"));
    }
    using namespace Lot17Palette;
    using Ranch::Job;
    const float S = FMath::Min(Canvas->SizeX/1920.f,Canvas->SizeY/980.f);
    const float Right = Canvas->SizeX/S-40, Bottom = Canvas->SizeY/S-40;
    auto Sprite = [&](FName Name,float X,float Y,float W,float H,FLinearColor Tint=FLinearColor::White,float Fill=1.f) {
        if (Fill>0) DrawTexture(Art.FindRef(Name),X*S,Y*S,W*S*Fill,H*S,0,0,Fill,1,Tint);
    };
    auto Panel = [&](float X,float Y,float W,float H) {
        // Preserve the texture's 8 px corners at any panel size.
        for (int I=0; I<3; ++I)
            for (int J=0; J<3; ++J)
            {
                const float U[] = {0,.25,.75,1}, A[] = {0,16,W-16,W}, B[] = {0,16,H-16,H};
                DrawTexture(Art.FindRef("Panel"),(X+A[I])*S,(Y+B[J])*S,(A[I+1]-A[I])*S,(B[J+1]-B[J])*S,
                    U[I],U[J],U[I+1]-U[I],U[J+1]-U[J]);
            }
    };
    auto Label = [&](const FString& Str,float X,float Y,FLinearColor Color=Lot17Palette::Stucco,float Px=21,FName Font="Bold") {
        FCanvasTextItem Item({X*S,Y*S},FText::FromString(Str),FSlateFontInfo(Faces.Get(),Px*S*.75f,Font),Color);
        Canvas->DrawItem(Item);
    };
    auto Key = [&](const FString& K,const FString& Action,float X,float Y,float W=36) {
        Sprite("Key",X,Y,W,37);
        Label(K,X+W*.5f-K.Len()*5.8f,Y+4,Iron,20);
        Label(Action,X+W+10,Y+4,Stucco,20);
    };
    auto Gauge = [&](float X,float Y,float W,float Fill) {
        Sprite("TapeEmpty",X,Y,W,25);
        Sprite("TapeFill",X,Y,W,25,FLinearColor::White,FMath::Clamp(Fill,0.f,1.f));
    };
    auto Ribbon = [&](const FString& Str,float Y) {
        Sprite("Ribbon",40,Y,225,43,FlagOrange);
        Label(Str,60,Y+6,Iron,24,"Readout");
    };
    if (!Machine)
    {
        Panel(40,Bottom-66,337,66);
        Sprite("OnFoot",60,Bottom-51,34,34,Mist);
        const auto* Walker = Cast<ARanchWalker>(PlayerOwner->GetPawn());
        Key(TEXT("E"),Walker && Walker->Visiting ? TEXT("Return to sale") : TEXT("Operate track loader"),112,Bottom-51);
        return;
    }
    const auto& Rig = Machine->Rig;
    const ALanaiSite& Site = *Machine->Site;
    const auto& Plan = Site.Plan;
    const Job Task = Plan.Next();
    const auto& Sale = *Machine->Sale;
    auto Money = [](int Cents) { return FString(TEXT("$"))+FText::AsNumber(Cents/100).ToString(); };
    auto Buyers = [&](float X,float Y) {
        Panel(X,Y,554,127);
        Sprite("Dogs",X+19,Y+19,36,36,LoaderGold);
        Label(TEXT("Jo & Scout    Open grass and a place to lounge"),X+70,Y+24,Stucco,20);
        Sprite("Shade",X+19,Y+72,36,36,LoaderGold);
        Label(TEXT("The Riveras    Shade, flowers and lakeside dining"),X+70,Y+78,Stucco,20);
    };
    if (Sale.Album && Sale.HasAlbum())
    {
        const auto& Last = Sale.Latest;
        const float W = 855, Top = (Bottom-596)/2, X0 = (Right+40)/2-W-16;
        Panel(X0-22,Top-30,2*W+76,704);
        Label(TEXT("Lakeview Ranch"),X0,Top,Stucco,36,"Display");
        Label(TEXT("Sold   ")+Money(Last.Price.Offers[Last.Buyer])+TEXT("     /     Net   ")+Money(Last.Price.Net(Last.Buyer)),
            X0+1250,Top+4,LoaderGold,28);
        for (int I=0; I<2; ++I)
        {
            const float X = X0+I*(W+32);
            DrawTexture(I ? Sale.AfterImage.Get() : Sale.BeforeImage.Get(),X*S,(Top+74)*S,W*S,W*.5625f*S,0,0,1,1);
            Label(I ? TEXT("Closing day") : TEXT("Purchase day"),X,Top+570,Stucco,33,"Marker");
        }
        Label(TEXT("Release P to go back"),X0+1486,Top+615,Mist,19);
        return;
    }
    if (Sale.Active())
    {
        const auto& Price = Sale.Price;
        const auto& Picks = Sale.Picks;
        const bool Editing = Sale.Mode==EMarket::Finish;
        const bool Sold = Sale.Sold();
        const float X0 = Right-480;
        Panel(40,40,473,112);
        Sprite(Sold ? "Sold" : Editing ? "Paint" : "Offer",61,61,48,48,FlagOrange);
        Label(Sold ? TEXT("Sold") : Editing ? TEXT("Finish the ranch") : TEXT("Two offers"),125,57,Stucco,29,"Display");
        Label(FString::Printf(TEXT("%d m² lawn     %d m² shade     %d / 3 views"),Price.Lawn,Price.Shade,Price.Rays),64,110,Mist,21);
        if (!Sale.Error.IsEmpty() || !Machine->Message.IsEmpty())
        {
            Panel(40,163,630,55);
            Label(Sale.Error.IsEmpty() ? Machine->Message : Sale.Error,60,176,LoaderGold);
        }
        if (Editing)
        {
            Buyers(Right-554,40);
            Panel(40,Bottom-181,883,181);
            Ribbon(TEXT("Make it yours"),Bottom-166);
            auto Option = [&](float X,FName Icon,const TCHAR* Name,const TCHAR* Choice,const TCHAR* K) {
                Sprite(Icon,X,Bottom-105,37,37,LoaderGold);
                Label(Name,X+47,Bottom-99,Mist,20);
                Key(K,Choice,X,Bottom-56);
            };
            Option(62,"Paint",TEXT("Paint     $12,000"),Picks.Paint==0 ? TEXT("Choose paint") :
                Picks.Paint==1 ? TEXT("Oyster white") : TEXT("Sea glass"),TEXT("1"));
            Option(350,"Landscape",TEXT("Yard     $8,500"),Picks.Yard==0 ? TEXT("Choose yard") :
                Picks.Yard==1 ? TEXT("Open lawn") : TEXT("Flower beds"),TEXT("2"));
            Option(638,"Stage",TEXT("Stage     $4,500"),Picks.Furniture==0 ? TEXT("Furnish patio") :
                Picks.Furniture==1 ? TEXT("Lounge") : TEXT("Dining table"),TEXT("3"));
            Panel(Right-653,Bottom-133,653,133);
            Key(TEXT("O"),TEXT("List house"),Right-628,Bottom-111);
            Label(TEXT("Total invested    ")+Money(Price.Cost),Right-318,Bottom-108,LoaderGold,23);
            Key(TEXT("C"),TEXT("View"),Right-628,Bottom-55);
            Key(TEXT("V"),TEXT("Doorway"),Right-493,Bottom-55);
            Key(TEXT("E"),TEXT("Walk"),Right-304,Bottom-55);
            Key(TEXT("K"),TEXT("Save"),Right-152,Bottom-55);
            return;
        }
        Panel(X0,40,480,475);
        Label(TEXT("Closing statement"),X0+24,62,Stucco,27);
        auto Row = [&](const TCHAR* Name,int Value,float Y) {
            Label(Name,X0+24,Y,Mist,21,"Medium");
            Label(Money(Value),X0+318,Y,Stucco,22,"Readout");
        };
        Row(TEXT("Purchase"),Price.Purchase,119);
        Row(TEXT("Equipment"),Price.Equipment,158);
        Row(TEXT("Timber lanai"),Plan.Cents(),197);
        Row(TEXT("Paint"),Picks.PaintCents(),236);
        Row(TEXT("Landscaping"),Picks.YardCents(),275);
        Row(TEXT("Furniture"),Picks.StageCents(),314);
        DrawRect(IronMid,X0*S,359*S,480*S,3*S);
        Row(TEXT("Total invested"),Price.Cost,378);
        Row(Sold ? TEXT("Sale price") : TEXT("Selected offer"),Price.Offers[Sale.Selected],428);
        const float Top = Bottom-218;
        if (!Sold)
        {
            for (int I=0; I<2; ++I)
            {
                const float X = 40+I*575;
                Panel(X,Top,555,218);
                if (I==Sale.Selected) DrawRect(FlagOrange,X*S,Top*S,555*S,5*S);
                Key(I ? TEXT("2") : TEXT("1"),I ? TEXT("The Riveras") : TEXT("Jo & Scout"),X+21,Top+21);
                Label(I==Sale.Selected ? TEXT("Selected") : TEXT(""),X+413,Top+27,Mist,20);
                Label(Money(Price.Offers[I]),X+20,Top+71,I==Price.Best() ? LoaderGold : Stucco,37,"Display");
                const FString Reason = I ? FString::Printf(TEXT("%d m² shade   /   %s   /   %s"),Price.Shade,
                    Picks.Furniture==2 ? TEXT("Dining") : TEXT("No dining set"),Picks.Yard==2 ? TEXT("Flowers") : TEXT("No beds"))
                    : FString::Printf(TEXT("%d m² open grass   /   %s"),Price.Lawn,Picks.Furniture==1 ? TEXT("Lounge") : TEXT("No lounge"));
                Label(Reason,X+21,Top+132,Mist,21);
                Label(FString::Printf(TEXT("Lake view premium    %s"),*Money(Price.Rays*(I ? 300000 : 100000))),
                    X+21,Top+170,Stucco,20,"Medium");
            }
        }
        else
        {
            Panel(40,Top,672,218);
            Ribbon(TEXT("Keys handed over"),Top+18);
            Label(Sale.Selected ? TEXT("Welcome home, Riveras!") : TEXT("Welcome home, Jo & Scout!"),62,Top+80,Stucco,31,"Display");
            Label(TEXT("A receipt and both doorway photos are in your album."),62,Top+144,Mist,21);
        }
        Panel(Right-603,Top,603,218);
        Label(Sold ? TEXT("You kept") : TEXT("You keep"),Right-577,Top+23,Mist,23);
        Label(Money(Price.Net(Sale.Selected)),Right-579,Top+61,LoaderGold,54,"Display");
        if (Sold)
        {
            Key(TEXT("P"),TEXT("Hold for photos"),Right-580,Top+155);
            Key(TEXT("E"),TEXT("Walk"),Right-347,Top+155);
            Key(TEXT("H H"),TEXT("Replay"),Right-199,Top+155,63);
        }
        else
        {
            Key(TEXT("Enter"),TEXT("Accept"),Right-580,Top+155,81);
            Key(TEXT("F"),TEXT("Restage"),Right-355,Top+155);
            Key(TEXT("V"),TEXT("View"),Right-166,Top+155);
        }
        return;
    }
    if (Site.Building && !Plan.Step) Buyers(Right-554,40);
    if (!Site.Building && Sale.HasAlbum())
    {
        Panel(Right-255,40,255,63);
        Key(TEXT("P"),TEXT("Hold for photos"),Right-238,54);
    }
    const bool Building = Site.Building, Done = Task==Job::Enjoy;
    const bool Down = Machine->Shed->IsDown();
    const float X = Right-740;
    const bool Marking = Task==Job::Mark && !Site.Crew;
    FString Notice = Machine->Message;
    if (!Building && Notice.IsEmpty() && Rig.Blocked) Notice = TEXT("Boundary reached. Reverse or steer away.");
    if (!Notice.IsEmpty())
    {
        Panel(40,40,628,61);
        Label(Notice,60,55,LoaderGold,23);
    }
    else if (!Building)
    {
        Panel(40,40,476,61);
        Sprite(Down ? "PostBeam" : "Demolish",57,53,35,35,FlagOrange);
        Label(Down ? (Plan.Step ? TEXT("B    Return to the lanai") : TEXT("B    Plan the timber lanai")) :
            TEXT("Take down the shed by the lake"),108,55);
    }
    if (Building)
    {
        if (Notice.IsEmpty())
        {
            Panel(40,40,543,68);
            Sprite("Lot",60,56,36,36,FlagOrange);
            Label(FString::Printf(TEXT("%s   /   6 x %.1f m     $%d"),Plan.Depth==300 ? TEXT("Compact") : TEXT("Deep"),
                Plan.Depth/100.,Plan.Cents()/100),113,58,Stucco,24);
        }
        const float Top = Bottom-164;
        Panel(40,Top,556,164);
        Ribbon(Site.Crew ? TEXT("Crew working") : TEXT("Timber lanai"),Top+15);
        Label(FString::Printf(TEXT("%d / 11 rafters"),Plan.Fastened()),414,Top+23,Mist,22,"Readout");
        FName Icon = Task<=Job::Grade ? "Grade" : Task<=Job::Screed ? "Pour" :
            Task==Job::Mark || Task==Job::Saw ? "Cut" : Task==Job::Nail ? "Nailer" : Done ? "View" : "PostBeam";
        Sprite(Site.Crew ? "Crew" : Icon,60,Top+72,36,36,LoaderGold);
        Label(Site.Prompt(),112,Top+73,Stucco,25);
        Gauge(62,Top+121,512,(Plan.Step+Site.Progress)/Plan.Complete);
        if (Site.Progress>0 && !Site.Crew)
            DrawRect(LoaderGold,(X+20)*S,(Bottom-60)*S,258*S*Site.Progress,4*S);
        Panel(X,Bottom-164,740,164);
        const float Y = Bottom-145;
        if (!Plan.Step)
        {
            Key(TEXT("1"),TEXT("Compact   18 m²"),X+20,Y);
            Key(TEXT("2"),TEXT("Deep   27 m²"),X+270,Y);
        }
        else if (Done)
            Key(TEXT("F"),TEXT("Finish the ranch and list it for sale"),X+20,Y);
        else if (Marking)
            Key(TEXT("A D"),FString::Printf(TEXT("Slide pencil    %+.1f cm"),Site.Pencil),X+20,Y,60);
        else
            Label(FString::Printf(TEXT("%d L poured     %d posts     %d beams     %d roof bays"),
                Plan.Liters(),Plan.Posts(),Plan.Beams(),Plan.Panels()),X+20,Y+4,Mist);
        if (!Done && !Site.Crew)
            Label(Marking && !Site.OnLine() ? TEXT("Align with orange line") : TEXT("Hold left mouse to work"),
                X+20,Y+54,LoaderGold,22);
        if (Done) Key(TEXT("E"),TEXT("Walk"),X+20,Y+49);
        if (Site.Crew || Plan.CanRepeat()) Key(TEXT("R"),Site.Crew ? TEXT("Stop crew") : TEXT("Repeat with crew"),X+345,Y+49);
        Key(TEXT("B"),TEXT("Loader"),X+20,Y+98);
        Key(TEXT("C"),TEXT("View"),X+169,Y+98);
        Key(TEXT("V"),TEXT("Doorway"),X+283,Y+98);
        Key(TEXT("K"),TEXT("Save"),X+452,Y+98);
        Key(TEXT("L"),TEXT("Load"),X+581,Y+98);
        return;
    }
    const float Top = Bottom-242;
    Panel(40,Top,540,242);
    Ribbon(TEXT("Track loader"),Top+19);
    Label(FString::Printf(TEXT("%s   %.1f km/h"),Rig.Speed<0 ? TEXT("REV") : TEXT("FWD"),FMath::Abs(Rig.Speed)*.036),
        394,Top+24,Stucco,25,"Readout");
    Sprite("Bucket",62,Top+80,35,35,LoaderGold);
    Label(TEXT("Bucket"),110,Top+85);
    Label(FString::Printf(TEXT("%d / 520 L"),Rig.Bucket/1000),438,Top+82,Stucco,25,"Readout");
    Gauge(62,Top+128,496,Rig.Bucket/float(Rig.Capacity));
    Label(FString::Printf(TEXT("Load  %.0f%%"),Rig.Load*100),62,Top+184,Mist,24,"Readout");
    Label(FString::Printf(TEXT("Lift  %.0f°"),Rig.Lift),261,Top+184,Mist,24,"Readout");
    Label(FString::Printf(TEXT("Tilt  %.0f°"),Rig.Curl),423,Top+184,Mist,24,"Readout");
    Panel(X,Bottom-162,740,162);
    const float Y = Bottom-146;
    if (Done) Key(TEXT("F"),TEXT("Finish & sell"),X+20,Y);
    else if (Plan.Step) Key(TEXT("B"),TEXT("Lanai"),X+20,Y);
    else
    {
        Key(TEXT("1"),TEXT("Doors"),X+20,Y);
        Key(TEXT("2"),TEXT("Side"),X+165,Y);
    }
    Key(TEXT("3"),TEXT("Park"),X+290,Y);
    Key(TEXT("V"),TEXT("Doorway"),X+426,Y);
    Key(TEXT("E"),TEXT("Exit"),X+600,Y);
    Key(TEXT("WASD"),TEXT("Drive"),X+20,Y+48,80);
    Key(TEXT("Up/Dn"),TEXT("Lift"),X+200,Y+48,80);
    Key(TEXT("L/R"),TEXT("Curl / tip"),X+354,Y+48,60);
    Key(TEXT("Space"),TEXT("Dig"),X+563,Y+48,82);
    Key(TEXT("C"),TEXT("Camera"),X+20,Y+96);
    Key(TEXT("K"),TEXT("Save"),X+200,Y+96);
    Key(TEXT("L"),TEXT("Load"),X+354,Y+96);
    Key(TEXT("H"),TEXT("Reset"),X+563,Y+96);
}
