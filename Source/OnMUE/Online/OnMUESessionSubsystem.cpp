
#include "Online/OnMUESessionSubsystem.h"

#include "OnlineSubsystem.h"
#include "OnlineSubsystemUtils.h"
#include "OnlineSessionSettings.h"

void UOnMUESessionSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);

	if (IOnlineSubsystem* Subsystem = Online::GetSubsystem(GetWorld()))
	{
		SessionInterface = Subsystem->GetSessionInterface();
		UE_LOG(LogTemp, Log, TEXT("OnMUESessionSubsystem inicializado con subsistema: %s"), *Subsystem->GetSubsystemName().ToString());
	}
}

void UOnMUESessionSubsystem::CreateGameSession(int32 NumPublicConnections, FString MatchType)
{
	if (!SessionInterface.IsValid())
	{
		OnCreateSessionCompleteEvent.Broadcast(false);
		return;
	}

	// Prevención de sesiones fantasma: si ya existe NAME_GameSession, destruirla primero y encadenar
	if (SessionInterface->GetNamedSession(NAME_GameSession) != nullptr)
	{
		bCreateSessionOnDestroy = true;
		LastNumPublicConnections = NumPublicConnections;
		LastMatchType = MatchType;

		DestroyGameSession();
		return;
	}

	// Registrar el handle del delegado antes de lanzar la operación asíncrona
	CreateSessionCompleteHandle = SessionInterface->AddOnCreateSessionCompleteDelegate_Handle(
		FOnCreateSessionCompleteDelegate::CreateUObject(this, &ThisClass::OnCreateSessionComplete)
	);

	TSharedPtr<FOnlineSessionSettings> SessionSettings = MakeShareable(new FOnlineSessionSettings());
	SessionSettings->NumPublicConnections = NumPublicConnections;
	SessionSettings->bShouldAdvertise = true;
	SessionSettings->bAllowJoinInProgress = true;
	SessionSettings->bAllowJoinViaPresence = true;

	// Obligatorio para Steam Lobbies modernos en UE 5.7
	SessionSettings->bUsesPresence = true;
	SessionSettings->bUseLobbiesIfAvailable = true;

	// Detectar dinámicamente si estamos en modo local (NULL) o en Steam
	IOnlineSubsystem* Subsystem = Online::GetSubsystem(GetWorld());
	SessionSettings->bIsLANMatch = (Subsystem && Subsystem->GetSubsystemName() == FName("NULL"));

	// Clave personalizada para filtrar sesiones del proyecto dentro de AppID 480
	SessionSettings->Set(FName("MATCH_TYPE"), MatchType, EOnlineDataAdvertisementType::ViaOnlineServiceAndPing);

	const ULocalPlayer* LocalPlayer = GetWorld()->GetFirstLocalPlayerFromController();

	if (!LocalPlayer || !SessionInterface->CreateSession(*LocalPlayer->GetPreferredUniqueNetId(), NAME_GameSession, *SessionSettings))
	{
		SessionInterface->ClearOnCreateSessionCompleteDelegate_Handle(CreateSessionCompleteHandle);
		OnCreateSessionCompleteEvent.Broadcast(false);
	}

}

void UOnMUESessionSubsystem::DestroyGameSession()
{
	if (!SessionInterface.IsValid())
	{
		OnDestroySessionCompleteEvent.Broadcast(false);
		return;
	}

	DestroySessionCompleteHandle = SessionInterface->AddOnDestroySessionCompleteDelegate_Handle(
		FOnDestroySessionCompleteDelegate::CreateUObject(this, &ThisClass::OnDestroySessionComplete)
	);

	if (!SessionInterface->DestroySession(NAME_GameSession))
	{
		SessionInterface->ClearOnDestroySessionCompleteDelegate_Handle(DestroySessionCompleteHandle);
		OnDestroySessionCompleteEvent.Broadcast(false);
	}

}

void UOnMUESessionSubsystem::OnCreateSessionComplete(FName SessionName, bool bWasSuccessful)
{
	if (SessionInterface.IsValid())
	{
		SessionInterface->ClearOnCreateSessionCompleteDelegate_Handle(CreateSessionCompleteHandle);
	}

	OnCreateSessionCompleteEvent.Broadcast(bWasSuccessful);

	if (bWasSuccessful)
	{
		// Viajar al mapa de combate abriendo puerto de escucha para clientes
		if (UWorld* World = GetWorld())
		{
			World->ServerTravel(TEXT("/Game/FirstPerson/Lvl_FirstPerson?listen"));
		}
	}

}

void UOnMUESessionSubsystem::OnDestroySessionComplete(FName SessionName, bool bWasSuccessful)
{
	if (SessionInterface.IsValid())
	{
		SessionInterface->ClearOnDestroySessionCompleteDelegate_Handle(DestroySessionCompleteHandle);
	}

	OnDestroySessionCompleteEvent.Broadcast(bWasSuccessful);

	// Si se solicitó crear una nueva sesión mientras había una activa, ejecutarla ahora
	if (bWasSuccessful && bCreateSessionOnDestroy)
	{
		bCreateSessionOnDestroy = false;
		CreateGameSession(LastNumPublicConnections, LastMatchType);
	}

	
}


