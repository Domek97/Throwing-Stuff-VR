using Mutagen.Bethesda;
using Mutagen.Bethesda.Plugins;
using Mutagen.Bethesda.Plugins.Records;
using Mutagen.Bethesda.Skyrim;

if (args.Length == 2 && args[0] == "--dump")
{
    var dumpMod = SkyrimMod.CreateFromBinary(args[1], SkyrimRelease.SkyrimSE);
    Console.WriteLine($"Records: {dumpMod.EnumerateMajorRecords().Count()}");
    foreach (var global in dumpMod.Globals)
        Console.WriteLine($"GLOB {global.FormKey} {global.EditorID} = {global.RawFloat}");
    foreach (var quest in dumpMod.Quests)
    {
        Console.WriteLine($"QUST {quest.FormKey} {quest.EditorID} flags={quest.Flags} priority={quest.Priority} questFormVersion={quest.QuestFormVersion} recordFormVersion={quest.FormVersion} type={quest.Type} aliases={quest.Aliases.Count}");
        if (quest.VirtualMachineAdapter is null)
            continue;
        Console.WriteLine($"  VMAD version={quest.VirtualMachineAdapter.Version} objectFormat={quest.VirtualMachineAdapter.ObjectFormat}");
        foreach (var script in quest.VirtualMachineAdapter.Scripts)
        {
            Console.WriteLine($"  Script {script.Name} flags={script.Flags}");
            foreach (var property in script.Properties)
            {
                var value = property is ScriptObjectProperty objectProperty
                    ? $"{objectProperty.Object.FormKey} alias={objectProperty.Alias} unused={objectProperty.Unused}"
                    : property.GetType().Name;
                Console.WriteLine($"    {property.Name}: {value}");
            }
        }
        foreach (var aliasScript in quest.VirtualMachineAdapter.Aliases)
        {
            Console.WriteLine($"  VMAD alias {aliasScript.GetType().Name}");
            Console.WriteLine($"    Property={aliasScript.Property.Name}:{aliasScript.Property.Object.FormKey} alias={aliasScript.Property.Alias} unused={aliasScript.Property.Unused}");
            Console.WriteLine($"    Version={aliasScript.Version} ObjectFormat={aliasScript.ObjectFormat}");
            foreach (var script in aliasScript.Scripts)
                Console.WriteLine($"    Script={script.Name}");
        }
        foreach (var alias in quest.Aliases)
        {
            Console.WriteLine($"  Alias {alias.GetType().Name} id={alias.ID} name={alias.Name} type={alias.Type} flags={alias.Flags} forced={alias.ForcedReference.FormKey}");
            var adapterProperty = alias.GetType().GetProperty("VirtualMachineAdapter");
            if (adapterProperty?.GetValue(alias) is VirtualMachineAdapter aliasAdapter)
            {
                foreach (var script in aliasAdapter.Scripts)
                    Console.WriteLine($"    Alias script {script.Name}");
            }
        }
    }
    return 0;
}

if (args.Length == 3 && args[0] == "--verify")
{
    var baseMod = SkyrimMod.CreateFromBinary(args[1], SkyrimRelease.SkyrimSE);
    var generatedMod = SkyrimMod.CreateFromBinary(args[2], SkyrimRelease.SkyrimSE);
    var generatedRecords = generatedMod.EnumerateMajorRecords()
        .ToDictionary(record => record.FormKey);
    var errors = new List<string>();

    foreach (var baseRecord in baseMod.EnumerateMajorRecords())
    {
        if (!generatedRecords.TryGetValue(baseRecord.FormKey, out var generatedRecord))
        {
            errors.Add($"Missing original record {baseRecord.FormKey} {baseRecord.EditorID}");
            continue;
        }

        if (baseRecord.GetType() != generatedRecord.GetType() ||
            !string.Equals(baseRecord.EditorID, generatedRecord.EditorID, StringComparison.Ordinal))
        {
            errors.Add($"Original record identity changed: {baseRecord.FormKey} {baseRecord.EditorID}");
        }
    }

    var expectedCount = baseMod.EnumerateMajorRecords().Count() + 8;
    var generatedCount = generatedRecords.Count;
    if (generatedCount != expectedCount)
        errors.Add($"Expected {expectedCount} records, found {generatedCount}");

    if (errors.Count != 0)
    {
        foreach (var error in errors)
            Console.Error.WriteLine(error);
        return 4;
    }

    Console.WriteLine($"Verified {generatedCount - 8} retained records and 8 new MCM records.");
    return 0;
}

if (args.Length != 2)
{
    Console.Error.WriteLine("Usage: BuildMcmPlugin <input ThrowStuff.esp> <output ThrowStuff.esp>");
    Console.Error.WriteLine("       BuildMcmPlugin --dump <ThrowStuff.esp>");
    Console.Error.WriteLine("       BuildMcmPlugin --verify <input ThrowStuff.esp> <output ThrowStuff.esp>");
    return 2;
}

var inputPath = Path.GetFullPath(args[0]);
var outputPath = Path.GetFullPath(args[1]);

var mod = SkyrimMod.CreateFromBinary(inputPath, SkyrimRelease.SkyrimSE);

var settings = new (string EditorId, float DefaultValue)[]
{
    ("_SOL_preventingHits", 0.0f),
    ("_SOL_onlyPlayerHits", 1.0f),
    ("_SOL_chainExplosions", 1.0f),
    ("_SOL_potionChainExplosions", 0.0f),
    ("_SOL_followersGetAngry", 0.0f),
    ("_SOL_breakingIsCrime", 1.0f),
    ("_SOL_breakingDispelsInvis", 1.0f),
};

var reservedEditorIds = settings.Select(setting => setting.EditorId)
    .Append("_SOL_MCMQuest")
    .ToHashSet(StringComparer.OrdinalIgnoreCase);

var existingEditorIds = mod.EnumerateMajorRecords()
    .Select(record => record.EditorID)
    .Where(editorId => editorId is not null)
    .Cast<string>()
    .ToHashSet(StringComparer.OrdinalIgnoreCase);

var collisions = reservedEditorIds.Intersect(existingEditorIds, StringComparer.OrdinalIgnoreCase).ToArray();
if (collisions.Length != 0)
{
    Console.Error.WriteLine($"Input already contains reserved MCM records: {string.Join(", ", collisions)}");
    return 3;
}

var globals = new List<Global>();
foreach (var setting in settings)
{
    var global = new GlobalShort(mod);
    global.EditorID = setting.EditorId;
    global.Data = (short)setting.DefaultValue;
    global.FormVersion = 44;
    mod.Globals.Add(global);
    globals.Add(global);
}

var mcmQuest = new Quest(mod);
mcmQuest.EditorID = "_SOL_MCMQuest";
mcmQuest.Name = "Throwing Stuff VR MCM";
mcmQuest.Flags = (Quest.Flag)17; // Start Game Enabled | Run Once
mcmQuest.Priority = 0;
mcmQuest.QuestFormVersion = 255;
mcmQuest.FormVersion = 44;
mcmQuest.NextAliasID = 1;
mod.Quests.Add(mcmQuest);

var mcmScript = new ScriptEntry
{
    Name = "_SOL_MCM",
    Flags = ScriptEntry.Flag.Local,
};

foreach (var global in globals)
{
    var property = new ScriptObjectProperty
    {
        Name = global.EditorID!,
        Alias = -1,
        Unused = 0,
    };
    property.Object.SetTo(global.FormKey);
    mcmScript.Properties.Add(property);
}

var questAdapter = new QuestAdapter
{
    Version = 5,
    ObjectFormat = 2,
};
questAdapter.Scripts.Add(mcmScript);
mcmQuest.VirtualMachineAdapter = questAdapter;

var playerAlias = new QuestAlias
{
    ID = 0,
    Type = QuestAlias.TypeEnum.Reference,
    Name = "PlayerAlias",
    Flags = 0,
};
playerAlias.ForcedReference.SetTo(FormKey.Factory("000014:Skyrim.esm"));
mcmQuest.Aliases.Add(playerAlias);

var aliasProperty = new ScriptObjectProperty
{
    Name = string.Empty,
    Alias = 0,
    Unused = 0,
};
aliasProperty.Object.SetTo(mcmQuest.FormKey);

var loadGameAliasScript = new ScriptEntry
{
    Name = "SKI_PlayerLoadGameAlias",
    Flags = ScriptEntry.Flag.Local,
};

var loadGameAliasAdapter = new QuestFragmentAlias
{
    Property = aliasProperty,
    Version = 5,
    ObjectFormat = 2,
};
loadGameAliasAdapter.Scripts.Add(loadGameAliasScript);
questAdapter.Aliases.Add(loadGameAliasAdapter);

Directory.CreateDirectory(Path.GetDirectoryName(outputPath)!);
mod.WriteToBinary(outputPath);
Console.WriteLine($"Created {settings.Length} MCM globals and quest {mcmQuest.EditorID}.");
Console.WriteLine($"Wrote {outputPath}");

return 0;
