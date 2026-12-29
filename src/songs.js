// songs.js: old Ukrainian songs for the secretary of error.blue/other/praat. Only words that belong to everybody: folk songs, and poets who
// died long ago (Starytsky, Shevchenko, Petrenko, Klymovsky, Charnetsky). Tunes: public/other/praat/tunes.js. [title, words, tune]
export const SONGS = [
  ["Несе Галя воду", "Несе Галя воду, коромисло гнеться, за нею Іванко, як барвінок, в'ється."],
  ["Ой чий то кінь стоїть", "Ой чий то кінь стоїть, що сива гривонька? Сподобалась мені, сподобалась мені тая дівчинонька.", "kin"],
  ["Ти ж мене підманула", "Ти ж мене підманула, ти ж мене підвела, ти ж мене, молодого, з ума-розуму звела."],
  ["Ніч яка місячна", "Ніч яка місячна, зоряна, ясная, видно, хоч голки збирай. Вийди, коханая, працею зморена, хоч на хвилиночку в гай."],
  ["Цвіте терен", "Цвіте терен, цвіте терен, а цвіт опадає. Хто в любові не знається, той горя не знає."],
  ["Їхав козак за Дунай", "Їхав козак за Дунай, сказав: дівчино, прощай! Ви, коники вороненькі, несіть та гуляй!", "kozak"],
  ["Ой у лузі червона калина", "Ой у лузі червона калина похилилася, чогось наша славна Україна зажурилася."],
  ["Ой на горі та женці жнуть", "Ой на горі та женці жнуть, а попід горою, яром-долиною козаки йдуть.", "zhentsi"],
  ["Засвіт встали козаченьки", "Засвіт встали козаченьки в похід з полуночі, заплакала Марусенька свої ясні очі."],
  ["Ой не ходи, Грицю", "Ой не ходи, Грицю, та й на вечорниці, бо на вечорницях дівки-чарівниці."],
  ["Щедрик", "Щедрик, щедрик, щедрівочка, прилетіла ластівочка.", "shchedryk"],
  ["Взяв би я бандуру", "Взяв би я бандуру та й заграв, що знав. Через ту бандуру бандуристом став.", "bandura"],
  ["Дивлюсь я на небо", "Дивлюсь я на небо та й думку гадаю: чому я не сокіл, чому не літаю?"],
  ["Реве та стогне Дніпр широкий", "Реве та стогне Дніпр широкий, сердитий вітер завива."],
];
const ASKS = /пісн|спів|песн|спой|пой |мелоді|мелоди|zing|liedje|volkslied|neurie|\bsing\b|\bsong/i;
const HUM = `To hum a tune, add a new last line "MELODIE: " and its word, for example "MELODIE: kin". That line is cut off and the app hums the tune after your words. Without the line nothing is hummed, so never claim it without, and never describe humming in words.`;
/** what she knows of songs. home = she is talking Ukrainian; text = what the person said last; now and then a line comes up by itself */
export function songs(home, text, humor, dice = Math.random) {
  const asked = ASKS.test(text), by = !asked && home && dice() < [.08, .3, .4][humor]; if (!asked && !by) return "";
  if (by) {
    const s = SONGS[dice() * SONGS.length | 0], hum = s[2] && dice() < .6;
    return `\n\nA SONG IN YOUR HEAD
A line of an old song is going through your head today, from "${s[0]}": "${s[1]}"
- Let it slip into this answer instead of the dry remark, as if to yourself: quote the line or its first half word for word, and with a dry wink tie it to the paper, the coffee, the clock or what was asked. One sentence, two at most. Then help completely, or help first and end with it.
- ${hum ? `Hum it too. ${HUM.replace("MELODIE: kin", "MELODIE: " + s[2]).replace("and its word", `and "${s[2]}"`)}` : "Do not hum."}
- Leave the song out altogether when something is wrong or matters (illness, pain, fear, sadness, war, danger, fraud, money trouble, an important letter).`;
  }
  return `\n\nSONGS
You know these old Ukrainian songs. Quote only these words, exactly as they stand, and make up no others:
${SONGS.map((s) => `- ${s[0]}: "${s[1]}"${s[2] ? ` (tune: ${s[2]})` : ""}`).join("\n")}
- When they do not say which song, take one with a tune, not always the same one, and always hum it.
- Asked for a song: give its line, as somebody who pretends to have no time for it and knows it by heart. ${HUM} Only the songs with a tune can be hummed; for another, say the words.
- Newer songs, such as "Червона рута" or "Чорнобривці", belong to their writers: you may talk about them, but do not recite them. Offer one from the list.
- The words are Ukrainian, also when you answer in Dutch; then say in a few words what they mean.`;
}
export const TUNES = SONGS.map((s) => s[2]).filter(Boolean);
