---
tags:
  - command
---

# /boxr

## Syntax

<!--cmd-syntax-start-->
```eqcommand
/boxr [option] | [option <setting>]
```
<!--cmd-syntax-end-->

## Description

<!--cmd-desc-start-->
Sends commands that control a variety of different software.
<!--cmd-desc-end-->

## Options

| Option | Description |
|--------|-------------|
| `Pause` | Pause the character |
| `Unpause` | Unpause the character |
| `Camp` | Camp in one spot, assist the MA within camp radius, and return to camp after battle |
| `Chase` | Chase the MA, and assist in battle |
| `Manual` | Do not chase, do not return to camp. This state behaves a little bit different between different boxes, see the [command tables](index.md) |
| `BurnNow` | Burn current target |
| `RaidAssistNum <N>` | Sets which Raid MA the character will assist: 1, 2, or 3. Currently not available in emulator clients |
| `Debug <setting>` | Turn debug logging for MQ2Boxr `on` or `off`. Without a setting, switches between them. This command is not relayed to CWTN/Kiss/rgmercs |
| `DryRun <key> <option>` | Print what an option would send for the automation with that key, without sending it. Works on any character, e.g. `/boxr dryrun kissassist camp`. `RaidAssistNum` also needs the number, e.g. `/boxr dryrun kissassist raidassistnum 1`. Keys: `rgmercs`, `kissassist`, `muleassist`, `entropy`, `alsokissassist`, `xgen`, `rgmercs.lua`, `kissassist-lua`, `cwtn` |
| `Help` | Print help text |

## Examples

- Using [MQ2EQBC](../mq2eqbc/index.md), this will issue a chase command to the rest of the group:

    ```eqcommand
    /bcg //boxr chase
    ```

- Using [MQ2DanNet](../mq2dannet/index.md) this will pause all toons in zone:

    ```eqcommand
    /dgza /boxr pause
    ```
