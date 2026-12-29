#include "Rules/GloamLinks.h"
#include "GloamRules.h"

namespace GloamLinks
{
	using G=EGift;
	struct FBook { EGloamHeroClass Who; FLink Links[Count]; };
	// The 0–7 positions are part of the persistent class definitions. They
	// follow a remapped skill, independently of which button now casts it.
	#define GLOAM_LINK(Name,Start,End,Gift) { TEXT(Name),Start,End,G::Gift }
	#define GLOAM_BOOK(Who,A,B,C) { EGloamHeroClass::Who,{A,B,C} }
	static constexpr FBook Books[] = {
	GLOAM_BOOK(Tidecaller, GLOAM_LINK("Moon Pull",0,2,Undertow),GLOAM_LINK("Sea Shelter",3,4,Rally),GLOAM_LINK("High Tide",6,5,Shock)),
	GLOAM_BOOK(Ashsmith, GLOAM_LINK("Copper Spark",0,1,Brand),GLOAM_LINK("Cold Rivets",4,3,Ward),GLOAM_LINK("Steam Hammer",2,7,Burst)),
	GLOAM_BOOK(Thornkeeper, GLOAM_LINK("Rose Snare",0,1,Bind),GLOAM_LINK("New Growth",4,3,Mend),GLOAM_LINK("Bramble Pact",5,6,Harvest)),
	GLOAM_BOOK(Stormrunner, GLOAM_LINK("Bright Wire",0,2,Shock),GLOAM_LINK("Slipstream",3,4,Rescue),GLOAM_LINK("Capacitor",5,7,Refill)),
	GLOAM_BOOK(Gravebinder, GLOAM_LINK("Ashen Tithe",0,2,Weaken),GLOAM_LINK("Grave Oil",3,4,Harvest),GLOAM_LINK("Final Chorus",6,5,Rally)),
	GLOAM_BOOK(Sunweaver, GLOAM_LINK("Prism Burn",0,1,Expose),GLOAM_LINK("Sun Salve",4,3,Mend),GLOAM_LINK("Zenith",2,7,Brand)),
	GLOAM_BOOK(Anchorite, GLOAM_LINK("Quarry Grip",0,2,Bind),GLOAM_LINK("Stone Psalm",4,3,Ward),GLOAM_LINK("Tectonic",5,6,Shock)),
	GLOAM_BOOK(Falconer, GLOAM_LINK("Broken Pinion",0,1,Weaken),GLOAM_LINK("Safe Eyrie",3,4,Rally),GLOAM_LINK("Stooping Dive",6,5,Burst)),
	GLOAM_BOOK(Rimeblade, GLOAM_LINK("Cold Edge",0,2,Chill),GLOAM_LINK("White Escape",4,3,Rescue),GLOAM_LINK("Frostbite",1,7,Expose)),
	GLOAM_BOOK(Glasswright, GLOAM_LINK("Glitter Cut",0,2,Expose),GLOAM_LINK("Clear Vessel",3,4,Refill),GLOAM_LINK("Prism Volley",6,5,Burst)),
	GLOAM_BOOK(Mistseer, GLOAM_LINK("Fog Bank",0,1,Chill),GLOAM_LINK("Cloud Step",4,3,Rescue),GLOAM_LINK("Hidden Sea",2,7,Undertow)),
	GLOAM_BOOK(Wreckdiver, GLOAM_LINK("Anchor Hook",0,1,Undertow),GLOAM_LINK("Air Pocket",3,4,Ward),GLOAM_LINK("Ballast",5,6,Shock)),
	GLOAM_BOOK(Dunestalker, GLOAM_LINK("Silt Veil",0,2,Weaken),GLOAM_LINK("Trail Rations",4,3,Refill),GLOAM_LINK("Noonday",5,7,Brand)),
	GLOAM_BOOK(Mothdancer, GLOAM_LINK("Silk Knot",0,1,Bind),GLOAM_LINK("Soft Wings",3,4,Rally),GLOAM_LINK("Night Nectar",6,2,Harvest)),
	GLOAM_BOOK(Sparkmason, GLOAM_LINK("Flux Arc",0,1,Shock),GLOAM_LINK("Ground Pin",4,3,Bind),GLOAM_LINK("Charged Cell",2,7,Refill)),
	GLOAM_BOOK(Starcaller, GLOAM_LINK("North Star",0,2,Expose),GLOAM_LINK("Pole Light",3,4,Rally),GLOAM_LINK("Graviton",5,7,Undertow)),
	GLOAM_BOOK(Saltknight, GLOAM_LINK("Salt Spray",0,1,Chill),GLOAM_LINK("Ivory Tower",3,4,Ward),GLOAM_LINK("Brine Shards",2,6,Burst)),
	GLOAM_BOOK(Marshwarden, GLOAM_LINK("Peat Sink",0,2,Bind),GLOAM_LINK("Reed Bed",4,3,Mend),GLOAM_LINK("Green Blight",5,7,Weaken)),
	GLOAM_BOOK(Emberfox, GLOAM_LINK("Brush Fire",0,1,Brand),GLOAM_LINK("Cinder Step",3,4,Rescue),GLOAM_LINK("Red Hunt",6,2,Harvest)),
	GLOAM_BOOK(Brewkeeper, GLOAM_LINK("Strong Spirits",0,2,Refill),GLOAM_LINK("House Round",4,3,Rally),GLOAM_LINK("Cork Burst",1,7,Shock)),
	GLOAM_BOOK(Hymnist, GLOAM_LINK("Low Note",0,1,Weaken),GLOAM_LINK("Resonance",3,4,Rally),GLOAM_LINK("Three Bells",6,5,Shock)),
	GLOAM_BOOK(Ironclad, GLOAM_LINK("Hammer Test",0,1,Expose),GLOAM_LINK("Folded Iron",4,3,Ward),GLOAM_LINK("Furnace",2,7,Brand)),
	GLOAM_BOOK(Moonhunter, GLOAM_LINK("Blue Trail",0,2,Chill),GLOAM_LINK("Quick Draw",3,4,Refill),GLOAM_LINK("Lunar Net",5,6,Bind)),
	GLOAM_BOOK(Revenant, GLOAM_LINK("Mortal Debt",0,1,Harvest),GLOAM_LINK("Return",4,3,Rescue),GLOAM_LINK("Ghost Light",7,5,Expose)),
	GLOAM_BOOK(Runesmith, GLOAM_LINK("Sealing Wax",0,2,Bind),GLOAM_LINK("Rune Plate",3,4,Ward),GLOAM_LINK("True Word",5,7,Burst)),
	GLOAM_BOOK(Cloudbinder, GLOAM_LINK("Downpour",0,1,Chill),GLOAM_LINK("Cloud Cover",4,3,Ward),GLOAM_LINK("Lightning Rod",2,7,Shock)),
	GLOAM_BOOK(Tuskguard, GLOAM_LINK("Gore Line",0,2,Expose),GLOAM_LINK("Herd Call",3,4,Rally),GLOAM_LINK("Trample",6,1,Burst)),
	GLOAM_BOOK(Kitewarden, GLOAM_LINK("Taut Cord",0,1,Undertow),GLOAM_LINK("Second Wind",4,3,Refill),GLOAM_LINK("Tail Spin",5,7,Weaken)),
	GLOAM_BOOK(Thornveil, GLOAM_LINK("Needle Net",0,2,Bind),GLOAM_LINK("Dewfall",3,4,Mend),GLOAM_LINK("Scarlet Seed",6,1,Harvest)),
	GLOAM_BOOK(Sandwright, GLOAM_LINK("Hot Glass",0,1,Brand),GLOAM_LINK("Hour Turn",4,3,Rescue),GLOAM_LINK("Buried City",5,7,Undertow)),
	GLOAM_BOOK(Dreamteller, GLOAM_LINK("Heavy Eyes",0,2,Weaken),GLOAM_LINK("Gentle Sleep",3,4,Rally),GLOAM_LINK("Wake",6,5,Expose)),
	GLOAM_BOOK(Pearlguard, GLOAM_LINK("Tide Pool",0,1,Chill),GLOAM_LINK("Pearl Mantle",4,3,Ward),GLOAM_LINK("Nacre Flash",2,7,Burst)),
	GLOAM_BOOK(Flintlock, GLOAM_LINK("Hot Barrel",0,2,Brand),GLOAM_LINK("Powder Tin",3,4,Refill),GLOAM_LINK("Dead Centre",5,6,Expose)),
	GLOAM_BOOK(Oathbreaker, GLOAM_LINK("Broken Seal",0,1,Weaken),GLOAM_LINK("Foul Pact",4,3,Harvest),GLOAM_LINK("Oath Chain",7,5,Bind)),
	GLOAM_BOOK(Swarmkeeper, GLOAM_LINK("Wax Seal",0,1,Bind),GLOAM_LINK("Royal Jelly",3,4,Rally),GLOAM_LINK("Hive Hunger",6,2,Harvest)),
	GLOAM_BOOK(Cometseer, GLOAM_LINK("Meteor Dust",0,2,Brand),GLOAM_LINK("Cold Orbit",4,3,Chill),GLOAM_LINK("Skyfall",5,7,Burst)),
	GLOAM_BOOK(Basaltborn, GLOAM_LINK("Black Rift",0,1,Undertow),GLOAM_LINK("Lava Crust",3,4,Ward),GLOAM_LINK("Venting",2,6,Brand)),
	GLOAM_BOOK(Fenrider, GLOAM_LINK("Swamp Fever",0,2,Weaken),GLOAM_LINK("Bank Leap",4,3,Rescue),GLOAM_LINK("Reed Trap",6,5,Bind)),
	GLOAM_BOOK(Mirage, GLOAM_LINK("Double Image",0,1,Expose),GLOAM_LINK("False Path",3,4,Weaken),GLOAM_LINK("Sand Sink",2,7,Undertow)),
	GLOAM_BOOK(Wirewalker, GLOAM_LINK("High Wire",0,2,Shock),GLOAM_LINK("Lifeline",4,3,Rescue),GLOAM_LINK("Copper Net",5,6,Bind)),
	GLOAM_BOOK(Orchidist, GLOAM_LINK("Sepal Curl",0,1,Bind),GLOAM_LINK("Sap Rise",3,4,Refill),GLOAM_LINK("Flower Gift",5,7,Rally)),
	GLOAM_BOOK(Galeheart, GLOAM_LINK("Low Pressure",0,2,Undertow),GLOAM_LINK("Updraft",4,3,Rescue),GLOAM_LINK("Sky Crack",6,5,Shock)),
	GLOAM_BOOK(Stagcaller, GLOAM_LINK("Antler Pin",0,1,Expose),GLOAM_LINK("Forest Rest",3,4,Rally),GLOAM_LINK("Green Roar",2,7,Shock)),
	GLOAM_BOOK(Cuttleblade, GLOAM_LINK("Ink Screen",0,2,Weaken),GLOAM_LINK("Jet Escape",4,3,Refill),GLOAM_LINK("Eight Arms",5,6,Undertow)),
	GLOAM_BOOK(Starforger, GLOAM_LINK("Molten Speck",0,1,Brand),GLOAM_LINK("Sky Shield",3,4,Ward),GLOAM_LINK("Star Split",7,2,Burst)),
	GLOAM_BOOK(Tollkeeper, GLOAM_LINK("Exact Fare",0,2,Harvest),GLOAM_LINK("Safe Return",4,3,Mend),GLOAM_LINK("Closed Gate",5,6,Bind)),
	GLOAM_BOOK(Glacierborn, GLOAM_LINK("Blue Ice",0,1,Chill),GLOAM_LINK("Rime Plate",3,4,Ward),GLOAM_LINK("Ice Break",6,5,Shock)),
	GLOAM_BOOK(Spindrifter, GLOAM_LINK("Rogue Wave",0,2,Shock),GLOAM_LINK("Cold Foam",4,3,Chill),GLOAM_LINK("Undercurrent",5,7,Undertow)),
	GLOAM_BOOK(Scorchwing, GLOAM_LINK("Wild Spark",0,1,Brand),GLOAM_LINK("Warm Ash",3,4,Mend),GLOAM_LINK("Solar Dive",2,7,Burst)),
	GLOAM_BOOK(Gravetinker, GLOAM_LINK("Loose Joint",0,2,Weaken),GLOAM_LINK("Bone Plate",4,3,Ward),GLOAM_LINK("Bone Magnet",6,5,Undertow)),
	GLOAM_BOOK(Aurorist, GLOAM_LINK("Polar Frost",0,1,Chill),GLOAM_LINK("Curtain Call",3,4,Rally),GLOAM_LINK("Ribbon Cut",5,7,Expose)),
	GLOAM_BOOK(Goldhand, GLOAM_LINK("Coin Strike",0,2,Shock),GLOAM_LINK("Mint Reserve",4,3,Refill),GLOAM_LINK("King's Due",6,1,Harvest)),
	GLOAM_BOOK(Nightjar, GLOAM_LINK("Quiet Prey",0,1,Expose),GLOAM_LINK("Black Wing",3,4,Rescue),GLOAM_LINK("Flock",2,7,Weaken)),
	GLOAM_BOOK(Stormscar, GLOAM_LINK("Blue Scar",0,2,Shock),GLOAM_LINK("Static Coat",4,3,Ward),GLOAM_LINK("Live Wound",6,5,Brand)),
	GLOAM_BOOK(Coralwright, GLOAM_LINK("Reef Knot",0,1,Bind),GLOAM_LINK("Tidal Rest",3,4,Mend),GLOAM_LINK("Reef Heart",5,7,Rally)),
	};
	#undef GLOAM_BOOK
	#undef GLOAM_LINK
	static constexpr int32 Start=static_cast<int32>(EGloamHeroClass::Tidecaller);
	static_assert(UE_ARRAY_COUNT(Books)==GloamCount<EGloamHeroClass>()-Start);
	const FLink* Rule(EGloamHeroClass Class,int32 Index)
	{
		const int32 I=GloamIndex(Class)-Start;
		if (I<0 || I>=int32(UE_ARRAY_COUNT(Books)) || Index<0 || Index>=Count) { return nullptr; }
		checkSlow(Books[I].Who==Class);
		return &Books[I].Links[Index];
	}

	FString Explain(EGloamHeroClass Class,const FLink& R)
	{
		static const TCHAR* Notes[]={
			TEXT("Gain a 13% ward for 4s."), TEXT("Recover 8% health."), TEXT("Restore 5% health to nearby allies and yourself."),
			TEXT("Recover 20% of your gauge."), TEXT("Blast nearby foes back for 65% weapon damage."),
			TEXT("Pull nearby foes in for 55% weapon damage."), TEXT("Root nearby foes for 1.8s."), TEXT("Chill nearby foes for 4s."),
			TEXT("Expose the closest foe for 5s (+12% damage)."), TEXT("Weaken nearby attacks by 22% for 4s."),
			TEXT("Blast the closest foe and its neighbors for 85% weapon damage."),
			TEXT("Hit the nearest foe for 120% fire damage."), TEXT("Gain a 9% ward and heal 4%."),
			TEXT("Deal 70% weapon damage to the nearest foe. Heal 5% on hit.")
		};
		static_assert(UE_ARRAY_COUNT(Notes)==static_cast<int32>(G::Count));
		const auto& Kit=GloamRules::Class(Class);
		return FString::Printf(TEXT("%s then %s within 4s. %s Recharges in 6s."),
			*GloamRules::Spell(Kit.Spells[R.Start]).Name.ToString(),*GloamRules::Spell(Kit.Spells[R.End]).Name.ToString(),Notes[GloamIndex(R.Gift)]);
	}

	void FSequence::Released(EGloamHeroClass Class,uint8 Lit,EGloamSpell Spell,double Time)
	{
		if (!Lit || Class<EGloamHeroClass::Tidecaller || Class>=EGloamHeroClass::Count || Spell==EGloamSpell::None) { return; }
		const auto& Kit=GloamRules::Class(Class);
		for (int32 I=0;I<Count;++I)
		{
			if (!(Lit&(1<<I))) { continue; }
			const FLink& R=*Rule(Class,I);
			if (Spell==Kit.Spells[R.Start]) { Began[I]=Time; }
			if (Spell==Kit.Spells[R.End] && Time>=Ready[I] && Began[I]<=Time && Time-Began[I]<=Window)
			{
				Began[I]=-10.; Ready[I]=Time+Rest; Pending|=1<<I;
			}
		}
	}
}
