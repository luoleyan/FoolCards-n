#include "Rules/FoolCardsMatchSubsystem.h"

namespace
{
	using namespace FoolCards::Core;

	FFoolCardInstanceUE ToUECard(const FCardInstance& Src)
	{
		FFoolCardInstanceUE Dst;
		Dst.CardId = Src.CardId;
		Dst.Suit = static_cast<EFoolCardSuit>(Src.Suit);
		Dst.Rank = static_cast<EFoolCardRank>(Src.Rank);
		return Dst;
	}

	FFoolScoreBreakdownUE ToUEScore(const FScoreBreakdown& Src)
	{
		FFoolScoreBreakdownUE Dst;
		Dst.bActivated = Src.bActivated;
		Dst.BaseCardPoints = Src.BaseCardPoints;
		Dst.BestHandRank = static_cast<EFoolHandRank>(Src.BestHandRank);
		Dst.HandBonus = Src.HandBonus;
		Dst.EffectBonus = Src.EffectBonus;
		Dst.TotalScore = Src.TotalScore;
		for (int32_t Id : Src.HandEvaluation.ContributingCardIds)
		{
			Dst.ContributingCardIds.Add(Id);
		}
		for (const FWildcardAssignment& W : Src.HandEvaluation.WildcardAssignments)
		{
			FFoolWildcardAssignmentUE WUE;
			WUE.OriginalCardId = W.OriginalCardId;
			WUE.AssignedSuit = static_cast<EFoolCardSuit>(W.AssignedSuit);
			WUE.AssignedRank = static_cast<EFoolCardRank>(W.AssignedRank);
			Dst.WildcardAssignments.Add(WUE);
		}
		return Dst;
	}

	FFoolActionResultUE ToUEResult(const FActionResult& Src)
	{
		FFoolActionResultUE Dst;
		Dst.bSuccess = Src.bSuccess;
		Dst.Error = static_cast<EFoolActionError>(Src.Error);
		Dst.Message = UTF8_TO_TCHAR(Src.Message.c_str());
		return Dst;
	}
}

void UFoolCardsMatchSubsystem::StartNewMatch(
	int64 Seed, bool bEnableTurnTimer, EFoolAIDifficulty AIDifficulty)
{
	Engine.StartNewMatch(
		static_cast<uint64_t>(Seed),
		bEnableTurnTimer,
		static_cast<FoolCards::Core::EAIDifficulty>(AIDifficulty));
	BroadcastViewUpdate();
}

FFoolActionResultUE UFoolCardsMatchSubsystem::StagePlayerCard(int32 CardId, int32 ArenaIndex)
{
	const FFoolActionResultUE Res = ToUEResult(Engine.StagePlayerCard(CardId, ArenaIndex));
	if (Res.bSuccess)
	{
		BroadcastViewUpdate();
	}
	return Res;
}

FFoolActionResultUE UFoolCardsMatchSubsystem::UndoStagedCard(int32 CardId)
{
	const FFoolActionResultUE Res = ToUEResult(Engine.UndoStagedCard(CardId));
	if (Res.bSuccess)
	{
		BroadcastViewUpdate();
	}
	return Res;
}

FFoolActionResultUE UFoolCardsMatchSubsystem::UndoLastStagedCard()
{
	const FFoolActionResultUE Res = ToUEResult(Engine.UndoLastStagedCard());
	if (Res.bSuccess)
	{
		BroadcastViewUpdate();
	}
	return Res;
}

FFoolActionResultUE UFoolCardsMatchSubsystem::SwapPlayerCard(int32 CardId)
{
	const FFoolActionResultUE Res = ToUEResult(Engine.SwapPlayerCard(CardId));
	if (Res.bSuccess)
	{
		BroadcastViewUpdate();
	}
	return Res;
}

FFoolActionResultUE UFoolCardsMatchSubsystem::SubmitPlayerTurn(bool bConfirmEmptyPass)
{
	const FFoolActionResultUE Res = ToUEResult(Engine.SubmitPlayerTurn(bConfirmEmptyPass));
	if (Res.bSuccess)
	{
		BroadcastViewUpdate();
	}
	return Res;
}

void UFoolCardsMatchSubsystem::SetPaused(bool bPaused)
{
	Engine.SetPaused(bPaused);
	BroadcastViewUpdate();
}

void UFoolCardsMatchSubsystem::SetTurnTimerEnabled(bool bEnabled)
{
	Engine.SetTurnTimerEnabled(bEnabled);
	BroadcastViewUpdate();
}

void UFoolCardsMatchSubsystem::TickTurnTimer(float DeltaSeconds)
{
	const int32 PrevTurn = Engine.GetTurnNumber();
	const auto PrevPhase = Engine.GetPhase();
	Engine.TickTurnTimer(DeltaSeconds);
	if (Engine.GetTurnNumber() != PrevTurn || Engine.GetPhase() != PrevPhase)
	{
		BroadcastViewUpdate();
	}
}

FFoolPlacementPreviewUE UFoolCardsMatchSubsystem::SimulatePlacementPreview(int32 CardId, int32 ArenaIndex) const
{
	const FoolCards::Core::FPlacementPreview Src = Engine.SimulatePlacementPreview(CardId, ArenaIndex);
	FFoolPlacementPreviewUE Dst;
	Dst.bLegal = Src.bLegal;
	Dst.Error = static_cast<EFoolActionError>(Src.Error);
	Dst.ArenaIndex = Src.ArenaIndex;
	Dst.CardId = Src.CardId;
	Dst.BeforeScore = ToUEScore(Src.BeforeScore);
	Dst.AfterScore = ToUEScore(Src.AfterScore);
	Dst.ScoreDelta = Src.ScoreDelta;
	return Dst;
}

FFoolScoreBreakdownUE UFoolCardsMatchSubsystem::GetPlayerArenaScoreWithStaged(int32 ArenaIndex) const
{
	return ToUEScore(Engine.EvaluatePlayerArenaWithStaged(ArenaIndex));
}

FFoolPlayerVisibleViewUE UFoolCardsMatchSubsystem::GetPlayerVisibleView() const
{
	const FoolCards::Core::FPlayerVisibleView Src = Engine.BuildPlayerVisibleView();
	FFoolPlayerVisibleViewUE Dst;
	Dst.MatchSeed = static_cast<int64>(Src.MatchSeed);
	Dst.AIDifficulty = static_cast<EFoolAIDifficulty>(Src.AIDifficulty);
	Dst.TurnNumber = Src.TurnNumber;
	Dst.TotalTurns = Src.TotalTurns;
	Dst.Phase = static_cast<EFoolMatchPhase>(Src.Phase);
	Dst.bPaused = Src.bPaused;
	Dst.bTurnTimerEnabled = Src.bTurnTimerEnabled;
	Dst.TurnTimeRemainingSeconds = Src.TurnTimeRemainingSeconds;
	Dst.bLowTimeWarning = Src.bLowTimeWarning;
	Dst.DeckRemainingCount = Src.DeckRemainingCount;
	Dst.OpponentHandCount = Src.OpponentHandCount;
	Dst.PlayerSwapsRemaining = Src.PlayerSwapsRemaining;
	Dst.PlayerCurrentTurnPlayLimit = Src.PlayerCurrentTurnPlayLimit;
	Dst.PlayerRemainingPlays = Src.PlayerRemainingPlays;
	Dst.bHasExtraPlayBonusActive = Src.bHasExtraPlayBonusActive;

	for (const auto& C : Src.PlayerHand)
	{
		Dst.PlayerHand.Add(ToUECard(C));
	}
	for (const auto& S : Src.PlayerStagedPlays)
	{
		FFoolStagedPlacementUE SUE;
		SUE.CardId = S.CardId;
		SUE.ArenaIndex = S.ArenaIndex;
		SUE.Card = ToUECard(S.Card);
		Dst.PlayerStagedPlays.Add(SUE);
	}
	for (const auto& C : Src.PublicDiscardPile)
	{
		Dst.PublicDiscardPile.Add(ToUECard(C));
	}
	for (const auto& A : Src.Arenas)
	{
		FFoolArenaViewUE AUE;
		AUE.ArenaIndex = A.ArenaIndex;
		AUE.bEffectRevealed = A.bEffectRevealed;
		AUE.RevealedEffectId = static_cast<EFoolArenaEffectId>(A.RevealedEffectId);
		for (const auto& C : A.PublicCards) { AUE.PublicCards.Add(ToUECard(C)); }
		for (const auto& C : A.PlayerCommitted) { AUE.PlayerCommitted.Add(ToUECard(C)); }
		for (const auto& C : A.AICommitted) { AUE.AICommitted.Add(ToUECard(C)); }
		AUE.PlayerScore = ToUEScore(A.PlayerScore);
		AUE.AIScore = ToUEScore(A.AIScore);
		AUE.Leader = static_cast<EFoolArenaWinner>(A.Leader);
		Dst.Arenas.Add(AUE);
	}

	Dst.FinalResult.Outcome = static_cast<EFoolMatchOutcome>(Src.FinalResult.Outcome);
	Dst.FinalResult.PlayerArenaWins = Src.FinalResult.PlayerArenaWins;
	Dst.FinalResult.AIArenaWins = Src.FinalResult.AIArenaWins;
	Dst.FinalResult.TiedArenas = Src.FinalResult.TiedArenas;
	Dst.FinalResult.PlayerTotalScore = Src.FinalResult.PlayerTotalScore;
	Dst.FinalResult.AITotalScore = Src.FinalResult.AITotalScore;

	Dst.PublicLog.Reserve(static_cast<int32>(Src.PublicLog.size()));
	for (const auto& Ev : Src.PublicLog)
	{
		FFoolMatchEventUE EvUE;
		EvUE.TurnNumber = Ev.TurnNumber;
		EvUE.ArenaIndex = Ev.ArenaIndex;
		EvUE.CardId = Ev.CardId;
		EvUE.Value = Ev.Value;
		EvUE.EffectId = static_cast<EFoolArenaEffectId>(Ev.EffectId);
		EvUE.Description = UTF8_TO_TCHAR(Ev.Description.c_str());
		Dst.PublicLog.Add(MoveTemp(EvUE));
	}
	return Dst;
}

FFoolDeckTrackerViewUE UFoolCardsMatchSubsystem::GetDeckTrackerView() const
{
	const FoolCards::Core::FDeckTrackerView Src = Engine.BuildDeckTrackerView();
	FFoolDeckTrackerViewUE Dst;
	Dst.UnknownPoolCount = Src.UnknownPoolCount;
	Dst.KnownVisibleCount = Src.KnownVisibleCount;
	Dst.Cards.Reserve(FoolCards::Core::kDeckSize);
	for (const auto& E : Src.Cards)
	{
		FFoolDeckTrackerEntryUE EUE;
		EUE.CardId = E.CardId;
		EUE.Suit = static_cast<EFoolCardSuit>(E.Suit);
		EUE.Rank = static_cast<EFoolCardRank>(E.Rank);
		EUE.Status = static_cast<EFoolCardTrackerStatus>(E.Status);
		Dst.Cards.Add(EUE);
	}
	return Dst;
}

bool UFoolCardsMatchSubsystem::VerifyDeckConservation() const
{
	return Engine.VerifyDeckConservation();
}

void UFoolCardsMatchSubsystem::BroadcastViewUpdate()
{
	OnMatchViewUpdated.Broadcast(GetPlayerVisibleView());
}
