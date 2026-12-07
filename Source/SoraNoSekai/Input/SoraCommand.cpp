#include "Input/SoraCommand.h"
#include "Characters/SoraPlayerCharacter.h"

bool USoraCommand_LightAttack::Execute(ASoraPlayerCharacter* Hero) { return Hero->LightAttack(); }
bool USoraCommand_HeavyAttack::Execute(ASoraPlayerCharacter* Hero) { return Hero->HeavyAttack(); }
bool USoraCommand_Dodge::Execute(ASoraPlayerCharacter* Hero)       { return Hero->Dodge(); }
bool USoraCommand_Skill::Execute(ASoraPlayerCharacter* Hero)       { return Hero->UseSkill(Slot); }
bool USoraCommand_Interact::Execute(ASoraPlayerCharacter* Hero)    { return Hero->Interact(); }
bool USoraCommand_QuickHeal::Execute(ASoraPlayerCharacter* Hero)   { return Hero->QuickHeal(); }

void USoraCommandInvoker::Run(USoraCommand* Command, ASoraPlayerCharacter* Hero, float Now)
{
	if (!Command || !Hero)
	{
		return;
	}

	if (Command->Execute(Hero))
	{
		Buffered = nullptr;
		History.Add(Command->GetName());
		if (History.Num() > 12)
		{
			History.RemoveAt(0);
		}
	}
	else if (Command->IsBufferable())
	{
		Buffered = Command; // try again as soon as the hero is free
		BufferedAt = Now;
	}
}

void USoraCommandInvoker::Tick(ASoraPlayerCharacter* Hero, float Now)
{
	if (!Buffered)
	{
		return;
	}
	if (Now - BufferedAt > BufferWindow)
	{
		Buffered = nullptr;
		return;
	}
	USoraCommand* Pending = Buffered;
	if (Pending->Execute(Hero))
	{
		Buffered = nullptr;
		History.Add(Pending->GetName() + TEXT(" (буфер)"));
		if (History.Num() > 12)
		{
			History.RemoveAt(0);
		}
	}
}
