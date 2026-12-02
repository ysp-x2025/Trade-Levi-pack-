import { useEffect, useMemo, useState } from 'react';
import {
  AlertTriangle,
  Check,
  Copy,
  Download,
  FileCode2,
  FolderOpen,
  RotateCcw,
  Search,
  ShieldAlert,
  ShieldCheck,
} from 'lucide-react';

type TabKey = 'overview' | 'files' | 'workflow' | 'compatibility' | 'config';
type ButtonLocation = 'TopLeft' | 'TopRight' | 'Custom' | 'Hidden';

interface ProjectFileEntry {
  path: string;
  size: number;
  isBinary: boolean;
  content: string | null;
}

interface ProjectFilesPayload {
  modId: string;
  targetVersion: string;
  abi: string;
  fileCount: number;
  rootWorkflow?: string | null;
  files: ProjectFileEntry[];
}

interface ModConfigState {
  version: number;
  enabled: boolean;
  showRefreshButton: boolean;
  buttonLocation: ButtonLocation;
  buttonOffsetX: number;
  buttonOffsetY: number;
  keybindKeyCode: number;
  protectTradedVillagers: boolean;
  requireWorkstation: boolean;
  bypassWorkHours: boolean;
  preventExploitWhenSlotsFilled: boolean;
  debugLogging: boolean;
}

const DEFAULT_CONFIG: ModConfigState = {
  version: 1,
  enabled: true,
  showRefreshButton: true,
  buttonLocation: 'TopLeft',
  buttonOffsetX: 0,
  buttonOffsetY: 0,
  keybindKeyCode: 31,
  protectTradedVillagers: true,
  requireWorkstation: true,
  bypassWorkHours: true,
  preventExploitWhenSlotsFilled: true,
  debugLogging: false,
};

interface SignatureEntry {
  kind?: string;
  typeinfo?: string;
  slot?: number;
  pattern?: string;
  verified?: boolean;
  status?: string;
}

const WORLD_MATRIX = [
  {
    environment: 'Single-player World',
    authority: 'Local Integrated Server',
    status: 'Supported (pending 1.26.66 symbols)',
    tone: 'amber' as const,
    detail:
      'Client process owns ServerLevel and EconomyTradeableComponent; native hooks regenerate offers and sync UpdateTradePacket locally.',
  },
  {
    environment: 'LAN World (Host)',
    authority: 'Local Integrated Server',
    status: 'Supported (pending 1.26.66 symbols)',
    tone: 'amber' as const,
    detail:
      'Host device runs authoritative villager logic and broadcasts regenerated offers to connected LAN guests.',
  },
  {
    environment: 'LAN World (Guest)',
    authority: 'Remote Host Device',
    status: 'Unsupported (Client-Only)',
    tone: 'red' as const,
    detail:
      'Guest client cannot mutate host villager memory; standard Bedrock protocol has no vanilla client-to-server cycle packet.',
  },
  {
    environment: 'Multiplayer / Realms',
    authority: 'Remote Server',
    status: 'Unsupported (Client-Only)',
    tone: 'red' as const,
    detail:
      'Server owns MerchantRecipeList. Client-side UI mutation would create a fake visual desync and is blocked by TradeRefreshEngine.',
  },
  {
    environment: 'Dedicated Server (BDS)',
    authority: 'Remote BDS Process',
    status: 'Requires Server-Side Plugin',
    tone: 'red' as const,
    detail:
      'LeviLauncher Preloader SDK has no server-side BDS component. Requires a companion server plugin (LeviLamina BDS or Endstone).',
  },
];

const TEST_LEDGER = [
  { item: 'GitHub Actions arm64-v8a Build', stage: 'CI/CD', status: 'Pending CI Run', note: 'Push to GitHub to run .github/workflows/build.yml.' },
  { item: 'libtrade_cycling.so ELF aarch64 Check', stage: 'CI/CD', status: 'Pending CI Run', note: 'Validated in workflow via file command.' },
  { item: 'trade_cycling-0.1.0-arm64-v8a.levipack Packaging', stage: 'CI/CD', status: 'Pending CI Run', note: 'Archive layout validated by Python script in CI.' },
  { item: 'LeviLauncher .levipack Import & Mod Menu', stage: 'Android Device', status: 'Pending Device Test', note: 'Uses verified pl::modmenu::ModuleBuilder & ConfigFile APIs.' },
  { item: 'Minecraft 1.26.66 Clean Launch', stage: 'Android Device', status: 'Pending Device Test', note: 'CompatibilityChecker skips unverified hooks to prevent crashes.' },
  { item: 'Trade Screen Button & Keybind (C)', stage: '1.26.66 Binary', status: 'Pending 1.26.66 Signatures', note: 'Awaiting verified Trade2ScreenController RTTI/pattern.' },
  { item: 'Actual Villager Offer Refresh & Protection', stage: '1.26.66 Binary', status: 'Pending 1.26.66 Signatures', note: 'Awaiting verified EconomyTradeableComponent signatures.' },
  { item: 'Dedicated / Remote Server Compatibility', stage: 'Architecture', status: 'Unsupported Client-Only', note: 'Requires companion server-side BDS/Endstone plugin.' },
];

function formatBytes(bytes: number): string {
  if (bytes < 1024) return `${bytes} B`;
  return `${(bytes / 1024).toFixed(1)} KB`;
}

export default function App() {
  const [activeTab, setActiveTab] = useState<TabKey>('overview');
  const [payload, setPayload] = useState<ProjectFilesPayload | null>(null);
  const [loadingFiles, setLoadingFiles] = useState<boolean>(true);
  const [loadError, setLoadError] = useState<string | null>(null);
  const [selectedPath, setSelectedPath] = useState<string>('src/TradeCycling.cpp');
  const [fileQuery, setFileQuery] = useState<string>('');
  const [copiedKey, setCopiedKey] = useState<string | null>(null);
  const [workflowVariant, setWorkflowVariant] = useState<'root' | 'standalone'>('root');
  const [config, setConfig] = useState<ModConfigState>(DEFAULT_CONFIG);

  useEffect(() => {
    let active = true;
    setLoadingFiles(true);
    fetch('/api/project-files')
      .then(async (res) => {
        if (!res.ok) throw new Error(`HTTP ${res.status}`);
        return (await res.json()) as ProjectFilesPayload;
      })
      .then((data) => {
        if (!active) return;
        setPayload(data);
        setLoadError(null);
        if (data.files.length > 0 && !data.files.some((f) => f.path === selectedPath)) {
          setSelectedPath(data.files[0].path);
        }
      })
      .catch((err: unknown) => {
        if (!active) return;
        setLoadError(err instanceof Error ? err.message : 'Failed to load workspace files.');
      })
      .finally(() => {
        if (active) setLoadingFiles(false);
      });
    return () => {
      active = false;
    };
  }, []);

  const filteredFiles = useMemo(() => {
    const files = payload?.files ?? [];
    const q = fileQuery.trim().toLowerCase();
    if (!q) return files;
    return files.filter((f) => f.path.toLowerCase().includes(q));
  }, [payload, fileQuery]);

  const selectedFile = useMemo(() => {
    return payload?.files.find((f) => f.path === selectedPath) ?? null;
  }, [payload, selectedPath]);

  const signatureEntries = useMemo(() => {
    const sigFile = payload?.files.find((f) => f.path === 'config/signatures_1_26_66.json');
    if (!sigFile?.content) return [];
    try {
      const parsed = JSON.parse(sigFile.content) as { symbols?: Record<string, SignatureEntry> };
      return Object.entries(parsed.symbols ?? {}).map(([name, entry]) => ({
        name,
        kind: entry.kind ?? 'unknown',
        target: entry.typeinfo ? `${entry.typeinfo}[slot ${entry.slot ?? 0}]` : entry.pattern || '(empty)',
        verified: Boolean(entry.verified),
        status: entry.status ?? 'Unverified',
      }));
    } catch {
      return [];
    }
  }, [payload]);

  const configJsonText = useMemo(() => JSON.stringify(config, null, 2), [config]);

  const copyText = async (key: string, text: string) => {
    try {
      await navigator.clipboard.writeText(text);
      setCopiedKey(key);
      window.setTimeout(() => setCopiedKey(null), 1600);
    } catch {
      // Clipboard blocked in restricted iframe context
    }
  };

  const downloadConfigJson = () => {
    const blob = new Blob([configJsonText + '\n'], { type: 'application/json' });
    const url = URL.createObjectURL(blob);
    const link = document.createElement('a');
    link.href = url;
    link.download = 'config.json';
    link.click();
    URL.revokeObjectURL(url);
  };

  const openFile = (filePath: string) => {
    setSelectedPath(filePath);
    setActiveTab('files');
  };

  const standaloneWorkflowYaml = useMemo(() => {
    return payload?.files.find((f) => f.path === '.github/workflows/build.yml')?.content ?? '';
  }, [payload]);

  const activeWorkflowYaml = workflowVariant === 'root' ? (payload?.rootWorkflow ?? '') : standaloneWorkflowYaml;

  const downloadWorkflowYml = () => {
    if (!activeWorkflowYaml) return;
    const blob = new Blob([activeWorkflowYaml], { type: 'text/yaml' });
    const url = URL.createObjectURL(blob);
    const link = document.createElement('a');
    link.href = url;
    link.download = 'build.yml';
    link.click();
    URL.revokeObjectURL(url);
  };

  const navItems: Array<{ key: TabKey; label: string }> = [
    { key: 'overview', label: 'Overview' },
    { key: 'files', label: 'Source Files' },
    { key: 'workflow', label: 'Workflow' },
    { key: 'compatibility', label: 'Compatibility' },
    { key: 'config', label: 'Config Builder' },
  ];

  const previewButtonStyle = useMemo(() => {
    if (!config.showRefreshButton || !config.enabled || config.buttonLocation === 'Hidden') {
      return null;
    }
    const baseLeft =
      config.buttonLocation === 'TopLeft'
        ? 112
        : config.buttonLocation === 'TopRight'
          ? 276
          : 194;
    const baseTop = 18;
    const clampedX = Math.max(8, Math.min(324, baseLeft + config.buttonOffsetX * 0.25));
    const clampedY = Math.max(8, Math.min(184, baseTop + config.buttonOffsetY * 0.25));
    return { left: `${clampedX}px`, top: `${clampedY}px` };
  }, [config]);

  return (
    <div className="min-h-screen bg-slate-50 text-slate-900">
      <header className="sticky top-0 z-20 border-b border-slate-200 bg-white/95 backdrop-blur-sm">
        <div className="mx-auto flex max-w-6xl items-center justify-between gap-8 px-6 py-4">
          <a
            href="#top"
            onClick={(e) => {
              e.preventDefault();
              setActiveTab('overview');
            }}
            className="text-lg font-bold tracking-tight text-slate-900 whitespace-nowrap shrink-0"
          >
            Trade Cycling
          </a>

          <nav className="flex items-center gap-6 overflow-x-auto" aria-label="Primary sections">
            {navItems.map((item) => {
              const active = activeTab === item.key;
              return (
                <button
                  key={item.key}
                  type="button"
                  onClick={() => setActiveTab(item.key)}
                  className={`py-1 text-sm font-medium transition-colors whitespace-nowrap shrink-0 border-b-2 ${
                    active
                      ? 'border-emerald-700 text-slate-950'
                      : 'border-transparent text-slate-600 hover:text-slate-900 hover:border-slate-300'
                  }`}
                >
                  {item.label}
                </button>
              );
            })}
          </nav>

          <div className="flex items-center shrink-0">
            <a
              href="/api/download-source"
              className="inline-flex items-center gap-2 rounded-lg bg-emerald-700 px-4 py-2 text-xs font-semibold text-white transition-colors hover:bg-emerald-800 whitespace-nowrap shrink-0 focus-visible:outline-2 focus-visible:outline-offset-2 focus-visible:outline-emerald-700"
            >
              <Download className="h-3.5 w-3.5" aria-hidden="true" />
              Download Source ZIP
            </a>
          </div>
        </div>
      </header>

      <main id="top" className="mx-auto max-w-6xl px-6 py-10 space-y-10">
        {activeTab === 'overview' && (
          <>
            <section className="grid grid-cols-1 gap-8 lg:grid-cols-12 items-stretch">
              <div className="lg:col-span-8 flex flex-col justify-between rounded-xl border border-slate-200 bg-white p-8">
                <div className="space-y-4">
                  <div className="flex flex-wrap items-center gap-2 text-xs font-medium text-slate-500">
                    <span>Minecraft Bedrock 1.26.66</span>
                    <span aria-hidden="true">·</span>
                    <span>Android arm64-v8a</span>
                    <span aria-hidden="true">·</span>
                    <span>preloader-android 0.2.3</span>
                    <span aria-hidden="true">·</span>
                    <span>C++20</span>
                  </div>
                  <h1 className="text-3xl font-bold tracking-tight text-slate-950 text-balance sm:text-4xl">
                    Native Villager Trade Cycling for LeviLauncher Android
                  </h1>
                  <p className="max-w-2xl text-[15px] leading-relaxed text-slate-600">
                    Clean-room C++20 native mod repository built against the official{' '}
                    <span className="font-mono text-xs text-slate-800">LiteLDev/preloader-android</span>{' '}
                    SDK. Provides the Trade GUI Refresh Button, hardware keybind support, typed
                    configuration persistence, and strict binary signature verification before any
                    hook is installed.
                  </p>
                </div>

                <div className="mt-8 grid grid-cols-2 gap-6 border-t border-slate-100 pt-6 sm:grid-cols-4">
                  <div>
                    <div className="text-xs text-slate-500">Mod ID</div>
                    <div className="mt-1 font-mono text-sm font-semibold text-slate-900">trade_cycling</div>
                  </div>
                  <div>
                    <div className="text-xs text-slate-500">Mod Type</div>
                    <div className="mt-1 font-mono text-sm font-semibold text-slate-900">preload-native</div>
                  </div>
                  <div>
                    <div className="text-xs text-slate-500">Target Binary</div>
                    <div className="mt-1 font-mono text-sm font-semibold text-slate-900 tabular-nums">1.26.66</div>
                  </div>
                  <div>
                    <div className="text-xs text-slate-500">Source Files</div>
                    <div className="mt-1 font-mono text-sm font-semibold text-slate-900 tabular-nums">
                      {payload ? payload.fileCount : '—'}
                    </div>
                  </div>
                </div>
              </div>

              <div className="lg:col-span-4 flex flex-col justify-between rounded-xl border border-slate-200 bg-white p-8">
                <div className="space-y-5">
                  <h2 className="text-base font-semibold text-slate-900">Mod &amp; Button Assets</h2>
                  <div className="flex items-center gap-5">
                    <div className="flex h-20 w-20 shrink-0 items-center justify-center rounded-lg border border-slate-200 bg-slate-900 p-2">
                      <img
                        src="/assets/mod_icon.png"
                        alt="Custom Trade Cycling mod icon"
                        className="h-full w-full object-contain"
                      />
                    </div>
                    <div className="space-y-1">
                      <div className="text-sm font-semibold text-slate-900">mod_icon.png</div>
                      <div className="font-mono text-xs text-slate-500 tabular-nums">256 × 256 RGBA PNG</div>
                      <div className="text-xs text-slate-600">Packaged for LeviLauncher mod list.</div>
                    </div>
                  </div>

                  <div className="flex items-center gap-5">
                    <div className="flex h-20 w-20 shrink-0 items-center justify-center rounded-lg border border-slate-200 bg-slate-100 p-4">
                      <img
                        src="/assets/refresh_icon.png"
                        alt="Custom Trade Cycling refresh button icon"
                        className="h-full w-full object-contain"
                      />
                    </div>
                    <div className="space-y-1">
                      <div className="text-sm font-semibold text-slate-900">refresh_icon.png</div>
                      <div className="font-mono text-xs text-slate-500 tabular-nums">64 × 64 Transparent PNG</div>
                      <div className="text-xs text-slate-600">Bound to Trade GUI touch button.</div>
                    </div>
                  </div>
                </div>

                <p className="mt-6 border-t border-slate-100 pt-4 text-xs leading-relaxed text-slate-500">
                  Original Java mod <span className="font-mono">henkelmax/trade-cycling</span> is All Rights
                  Reserved. Custom assets are shipped instead of copying ARR graphics.
                </p>
              </div>
            </section>

            <section className="rounded-xl border border-slate-200 bg-white p-8 space-y-6">
              <div className="flex flex-wrap items-center justify-between gap-4">
                <div>
                  <h2 className="text-lg font-semibold text-slate-900">Engineering &amp; Build Status</h2>
                  <p className="mt-1 text-sm text-slate-600">
                    Honest status of what is implemented versus what requires a 1.26.66 binary and CI runner.
                  </p>
                </div>
                <button
                  type="button"
                  onClick={() => setActiveTab('compatibility')}
                  className="rounded-lg border border-slate-300 bg-white px-4 py-2 text-xs font-semibold text-slate-800 hover:bg-slate-50 whitespace-nowrap shrink-0"
                >
                  View Compatibility Matrix
                </button>
              </div>

              <div className="overflow-x-auto">
                <table className="w-full text-left text-sm">
                  <thead>
                    <tr className="border-b border-slate-200 text-xs text-slate-500">
                      <th className="py-3 pr-4 font-medium">Component</th>
                      <th className="py-3 pr-4 font-medium">Status</th>
                      <th className="py-3 font-medium">Verification Details</th>
                    </tr>
                  </thead>
                  <tbody className="divide-y divide-slate-100">
                    <tr>
                      <td className="py-3.5 pr-4 font-medium text-slate-900">Preloader SDK Integration</td>
                      <td className="py-3.5 pr-4">
                        <span className="inline-flex items-center gap-1.5 text-xs font-semibold text-emerald-700">
                          <ShieldCheck className="h-4 w-4" aria-hidden="true" />
                          Verified Against SDK 0.2.3
                        </span>
                      </td>
                      <td className="py-3.5 text-slate-600">
                        Uses real <span className="font-mono text-xs">PL_REGISTER_MOD</span>,{' '}
                        <span className="font-mono text-xs">pl::config::ConfigFile</span>,{' '}
                        <span className="font-mono text-xs">pl::modmenu::ModuleBuilder</span>, and{' '}
                        <span className="font-mono text-xs">pl::modmenu::ButtonBuilder</span>.
                      </td>
                    </tr>
                    <tr>
                      <td className="py-3.5 pr-4 font-medium text-slate-900">1.26.66 Binary Signatures</td>
                      <td className="py-3.5 pr-4">
                        <span className="inline-flex items-center gap-1.5 text-xs font-semibold text-amber-700">
                          <AlertTriangle className="h-4 w-4" aria-hidden="true" />
                          Awaiting Local APK Extraction
                        </span>
                      </td>
                      <td className="py-3.5 text-slate-600">
                        All 8 entries in <span className="font-mono text-xs">signatures_1_26_66.json</span> are set to{' '}
                        <span className="font-mono text-xs">verified: false</span> so unverified offsets never crash the game.
                      </td>
                    </tr>
                    <tr>
                      <td className="py-3.5 pr-4 font-medium text-slate-900">ARM64 NDK Build &amp; .levipack</td>
                      <td className="py-3.5 pr-4">
                        <span className="inline-flex items-center gap-1.5 text-xs font-semibold text-amber-700">
                          <AlertTriangle className="h-4 w-4" aria-hidden="true" />
                          Pending GitHub Actions Run
                        </span>
                      </td>
                      <td className="py-3.5 text-slate-600">
                        Complete <span className="font-mono text-xs">.github/workflows/build.yml</span> and{' '}
                        <span className="font-mono text-xs">scripts/package.sh</span> ready; Android NDK is not in this web container.
                      </td>
                    </tr>
                    <tr>
                      <td className="py-3.5 pr-4 font-medium text-slate-900">Remote &amp; Dedicated Servers</td>
                      <td className="py-3.5 pr-4">
                        <span className="inline-flex items-center gap-1.5 text-xs font-semibold text-red-700">
                          <ShieldAlert className="h-4 w-4" aria-hidden="true" />
                          Requires Server Plugin
                        </span>
                      </td>
                      <td className="py-3.5 text-slate-600">
                        Bedrock servers are authoritative over villager offers. Client-only cycling is blocked on remote worlds.
                      </td>
                    </tr>
                  </tbody>
                </table>
              </div>
            </section>

            <section className="rounded-xl border border-slate-200 bg-white p-8 space-y-5">
              <h2 className="text-lg font-semibold text-slate-900">Quick Entry Files</h2>
              <div className="grid grid-cols-1 gap-4 sm:grid-cols-2 lg:grid-cols-3">
                {[
                  { path: 'CMakeLists.txt', desc: 'ARM64 NDK C++20 build & .levipack target' },
                  { path: 'src/TradeCycling.cpp', desc: 'Mod lifecycle, ModMenu & HookHandle ownership' },
                  { path: 'src/TradeRefresh.cpp', desc: 'Protection rules, anti-dupe & authority checks' },
                  { path: 'src/TradeScreen.cpp', desc: 'Trade GUI button overlay & Keybind C dispatch' },
                  { path: 'src/Compatibility.cpp', desc: '1.26.66 binary & signature safety gate' },
                  { path: '.github/workflows/build.yml', desc: 'Ubuntu CI build, ELF check & Release upload' },
                ].map((item) => (
                  <button
                    key={item.path}
                    type="button"
                    onClick={() => openFile(item.path)}
                    className="flex flex-col items-start rounded-lg border border-slate-200 p-4 text-left transition-colors hover:border-slate-300 hover:bg-slate-50"
                  >
                    <span className="font-mono text-xs font-semibold text-emerald-800">{item.path}</span>
                    <span className="mt-1.5 text-xs text-slate-600">{item.desc}</span>
                  </button>
                ))}
              </div>
            </section>
          </>
        )}

        {activeTab === 'files' && (
          <section className="grid grid-cols-1 gap-6 lg:grid-cols-12">
            <aside className="lg:col-span-4 rounded-xl border border-slate-200 bg-white p-4 space-y-4">
              <div className="flex items-center justify-between">
                <h2 className="text-sm font-semibold text-slate-900 flex items-center gap-2">
                  <FolderOpen className="h-4 w-4 text-slate-500" aria-hidden="true" />
                  TradeCycling/
                </h2>
                <span className="font-mono text-xs text-slate-500 tabular-nums">
                  {filteredFiles.length} files
                </span>
              </div>

              <div className="relative">
                <Search className="pointer-events-none absolute left-3 top-2.5 h-4 w-4 text-slate-400" aria-hidden="true" />
                <input
                  type="text"
                  value={fileQuery}
                  onChange={(e) => setFileQuery(e.target.value)}
                  placeholder="Filter files..."
                  aria-label="Filter project files"
                  className="w-full rounded-lg border border-slate-200 bg-slate-50 py-2 pl-9 pr-3 text-xs text-slate-900 placeholder:text-slate-400 focus:border-emerald-700 focus:bg-white focus:outline-none"
                />
              </div>

              {loadingFiles ? (
                <div className="space-y-2 py-2">
                  {Array.from({ length: 8 }).map((_, i) => (
                    <div key={i} className="h-8 animate-pulse rounded bg-slate-100" />
                  ))}
                </div>
              ) : loadError ? (
                <div className="rounded-lg border border-red-200 bg-red-50 p-3 text-xs text-red-700">
                  Failed to load files: {loadError}
                </div>
              ) : filteredFiles.length === 0 ? (
                <div className="py-6 text-center text-xs text-slate-500">
                  No files match "{fileQuery}".
                </div>
              ) : (
                <div className="max-h-[560px] space-y-1 overflow-y-auto pr-1">
                  {filteredFiles.map((file) => {
                    const active = file.path === selectedPath;
                    return (
                      <button
                        key={file.path}
                        type="button"
                        onClick={() => setSelectedPath(file.path)}
                        className={`flex w-full items-center justify-between gap-2 rounded-lg px-3 py-2 text-left text-xs transition-colors ${
                          active
                            ? 'bg-slate-900 text-white'
                            : 'text-slate-700 hover:bg-slate-100'
                        }`}
                      >
                        <span className="flex items-center gap-2 truncate font-mono">
                          <FileCode2 className="h-3.5 w-3.5 shrink-0 opacity-70" aria-hidden="true" />
                          <span className="truncate">{file.path}</span>
                        </span>
                        <span className={`shrink-0 font-mono text-[11px] tabular-nums ${active ? 'text-slate-300' : 'text-slate-400'}`}>
                          {formatBytes(file.size)}
                        </span>
                      </button>
                    );
                  })}
                </div>
              )}
            </aside>

            <div className="lg:col-span-8 rounded-xl border border-slate-200 bg-white overflow-hidden flex flex-col">
              <div className="flex items-center justify-between gap-4 border-b border-slate-200 px-5 py-3.5 bg-slate-50">
                <div className="min-w-0">
                  <div className="truncate font-mono text-xs font-semibold text-slate-900">
                    {selectedFile ? selectedFile.path : 'Select a file'}
                  </div>
                </div>
                {selectedFile && !selectedFile.isBinary && selectedFile.content && (
                  <button
                    type="button"
                    onClick={() => copyText('file', selectedFile.content ?? '')}
                    className="inline-flex items-center gap-1.5 rounded-md border border-slate-300 bg-white px-3 py-1.5 text-xs font-medium text-slate-700 hover:bg-slate-50 whitespace-nowrap shrink-0"
                  >
                    {copiedKey === 'file' ? <Check className="h-3.5 w-3.5 text-emerald-700" /> : <Copy className="h-3.5 w-3.5" />}
                    {copiedKey === 'file' ? 'Copied' : 'Copy'}
                  </button>
                )}
              </div>

              <div className="flex-1 overflow-auto p-5">
                {!selectedFile ? (
                  <p className="text-sm text-slate-500">Select a file from the project tree.</p>
                ) : selectedFile.isBinary ? (
                  <div className="flex flex-col items-center justify-center gap-4 py-12">
                    {selectedFile.path.endsWith('.png') && (
                      <img
                        src={`/${selectedFile.path}`}
                        alt={selectedFile.path}
                        className="h-32 w-32 rounded-lg border border-slate-200 bg-slate-900/5 object-contain p-3"
                      />
                    )}
                    <div className="text-center space-y-1">
                      <div className="font-mono text-sm font-semibold text-slate-900">{selectedFile.path}</div>
                      <div className="font-mono text-xs text-slate-500 tabular-nums">
                        Binary Asset · {formatBytes(selectedFile.size)}
                      </div>
                    </div>
                  </div>
                ) : (
                  <pre className="font-mono text-xs leading-6 text-slate-800 whitespace-pre overflow-x-auto">
                    {selectedFile.content}
                  </pre>
                )}
              </div>
            </div>
          </section>
        )}

        {activeTab === 'compatibility' && (
          <div className="space-y-8">
            <section className="rounded-xl border border-slate-200 bg-white p-8 space-y-5">
              <div>
                <h2 className="text-lg font-semibold text-slate-900">World &amp; Server Authority Matrix</h2>
                <p className="mt-1 text-sm text-slate-600">
                  Android native mods execute inside the client game process. Trade cycling is only valid where
                  this device owns the server simulation.
                </p>
              </div>
              <div className="overflow-x-auto">
                <table className="w-full text-left text-sm">
                  <thead>
                    <tr className="border-b border-slate-200 text-xs text-slate-500">
                      <th className="py-3 pr-4 font-medium">Environment</th>
                      <th className="py-3 pr-4 font-medium">Simulation Authority</th>
                      <th className="py-3 pr-4 font-medium">Support Status</th>
                      <th className="py-3 font-medium">Technical Reason</th>
                    </tr>
                  </thead>
                  <tbody className="divide-y divide-slate-100">
                    {WORLD_MATRIX.map((row) => (
                      <tr key={row.environment}>
                        <td className="py-3.5 pr-4 font-medium text-slate-900 whitespace-nowrap">{row.environment}</td>
                        <td className="py-3.5 pr-4 text-slate-600 whitespace-nowrap">{row.authority}</td>
                        <td className="py-3.5 pr-4 whitespace-nowrap">
                          <span
                            className={`inline-flex items-center gap-1.5 text-xs font-semibold ${
                              row.tone === 'amber' ? 'text-amber-700' : 'text-red-700'
                            }`}
                          >
                            {row.tone === 'amber' ? (
                              <AlertTriangle className="h-3.5 w-3.5" aria-hidden="true" />
                            ) : (
                              <ShieldAlert className="h-3.5 w-3.5" aria-hidden="true" />
                            )}
                            {row.status}
                          </span>
                        </td>
                        <td className="py-3.5 text-slate-600">{row.detail}</td>
                      </tr>
                    ))}
                  </tbody>
                </table>
              </div>
            </section>

            <section className="rounded-xl border border-slate-200 bg-white p-8 space-y-5">
              <div className="flex flex-wrap items-center justify-between gap-4">
                <div>
                  <h2 className="text-lg font-semibold text-slate-900">
                    Minecraft 1.26.66 Symbol Manifest (<span className="font-mono text-sm">config/signatures_1_26_66.json</span>)
                  </h2>
                  <p className="mt-1 text-sm text-slate-600">
                    Hooks remain safely disabled until each required <span className="font-mono text-xs">libminecraftpe.so</span>{' '}
                    symbol is extracted from a 1.26.66 ARM64 binary and marked verified.
                  </p>
                </div>
                <button
                  type="button"
                  onClick={() => openFile('config/signatures_1_26_66.json')}
                  className="rounded-lg border border-slate-300 bg-white px-4 py-2 text-xs font-semibold text-slate-800 hover:bg-slate-50 whitespace-nowrap shrink-0"
                >
                  Open JSON
                </button>
              </div>
              <div className="overflow-x-auto">
                <table className="w-full text-left text-sm">
                  <thead>
                    <tr className="border-b border-slate-200 text-xs text-slate-500">
                      <th className="py-3 pr-4 font-medium">Symbol</th>
                      <th className="py-3 pr-4 font-medium">Resolver</th>
                      <th className="py-3 pr-4 font-medium">Target</th>
                      <th className="py-3 font-medium">Verification State</th>
                    </tr>
                  </thead>
                  <tbody className="divide-y divide-slate-100">
                    {signatureEntries.map((entry) => (
                      <tr key={entry.name}>
                        <td className="py-3 pr-4 font-mono text-xs font-medium text-slate-900">{entry.name}</td>
                        <td className="py-3 pr-4 font-mono text-xs text-slate-600">{entry.kind}</td>
                        <td className="py-3 pr-4 font-mono text-xs text-slate-500">{entry.target}</td>
                        <td className="py-3 text-xs font-semibold text-amber-700">
                          {entry.verified ? 'Verified' : entry.status}
                        </td>
                      </tr>
                    ))}
                  </tbody>
                </table>
              </div>
            </section>

            <section className="rounded-xl border border-slate-200 bg-white p-8 space-y-5">
              <div>
                <h2 className="text-lg font-semibold text-slate-900">Verification &amp; Test Ledger</h2>
                <p className="mt-1 text-sm text-slate-600">
                  No device or CI test is marked passed prior to actual execution on target hardware.
                </p>
              </div>
              <div className="overflow-x-auto">
                <table className="w-full text-left text-sm">
                  <thead>
                    <tr className="border-b border-slate-200 text-xs text-slate-500">
                      <th className="py-3 pr-4 font-medium">Test Case</th>
                      <th className="py-3 pr-4 font-medium">Stage</th>
                      <th className="py-3 pr-4 font-medium">Current Status</th>
                      <th className="py-3 font-medium">Notes</th>
                    </tr>
                  </thead>
                  <tbody className="divide-y divide-slate-100">
                    {TEST_LEDGER.map((row) => (
                      <tr key={row.item}>
                        <td className="py-3 pr-4 font-medium text-slate-900">{row.item}</td>
                        <td className="py-3 pr-4 text-xs text-slate-600">{row.stage}</td>
                        <td className="py-3 pr-4 text-xs font-semibold text-slate-700 whitespace-nowrap">{row.status}</td>
                        <td className="py-3 text-slate-600">{row.note}</td>
                      </tr>
                    ))}
                  </tbody>
                </table>
              </div>
            </section>
          </div>
        )}

        {activeTab === 'config' && (
          <section className="grid grid-cols-1 gap-8 lg:grid-cols-12">
            <div className="lg:col-span-7 rounded-xl border border-slate-200 bg-white p-8 space-y-6">
              <div className="flex items-center justify-between gap-4">
                <div>
                  <h2 className="text-lg font-semibold text-slate-900">Mod Configuration Generator</h2>
                  <p className="mt-1 text-sm text-slate-600">
                    Mirrors <span className="font-mono text-xs">trade_cycling::ModConfig</span> for{' '}
                    <span className="font-mono text-xs">pl::config::ConfigFile</span>.
                  </p>
                </div>
                <button
                  type="button"
                  onClick={() => setConfig(DEFAULT_CONFIG)}
                  className="inline-flex items-center gap-1.5 rounded-lg border border-slate-300 bg-white px-3 py-2 text-xs font-medium text-slate-700 hover:bg-slate-50 whitespace-nowrap shrink-0"
                >
                  <RotateCcw className="h-3.5 w-3.5" aria-hidden="true" />
                  Reset Defaults
                </button>
              </div>

              <div className="grid grid-cols-1 gap-4 sm:grid-cols-2">
                {[
                  { key: 'enabled', label: 'Enable Trade Cycling' },
                  { key: 'showRefreshButton', label: 'Show Refresh Button' },
                  { key: 'protectTradedVillagers', label: 'Protect Traded Villagers (XP > 0)' },
                  { key: 'requireWorkstation', label: 'Require Linked Workstation' },
                  { key: 'bypassWorkHours', label: 'Bypass Villager Work Hours' },
                  { key: 'preventExploitWhenSlotsFilled', label: 'Anti-Dupe Input Slot Guard' },
                  { key: 'debugLogging', label: 'Debug Logging' },
                ].map((toggle) => {
                  const k = toggle.key as keyof ModConfigState;
                  const checked = Boolean(config[k]);
                  return (
                    <label
                      key={toggle.key}
                      className="flex items-center justify-between gap-3 rounded-lg border border-slate-200 px-4 py-3 text-sm cursor-pointer hover:bg-slate-50"
                    >
                      <span className="font-medium text-slate-800">{toggle.label}</span>
                      <input
                        type="checkbox"
                        checked={checked}
                        onChange={(e) => setConfig((prev) => ({ ...prev, [k]: e.target.checked }))}
                        className="h-4 w-4 accent-emerald-700"
                      />
                    </label>
                  );
                })}
              </div>

              <div className="space-y-2">
                <div className="text-sm font-medium text-slate-800">Button Location Preset</div>
                <div className="grid grid-cols-4 gap-2 rounded-lg bg-slate-100 p-1">
                  {(['TopLeft', 'TopRight', 'Custom', 'Hidden'] as ButtonLocation[]).map((loc) => (
                    <button
                      key={loc}
                      type="button"
                      onClick={() => setConfig((prev) => ({ ...prev, buttonLocation: loc }))}
                      className={`rounded-md px-3 py-2 text-xs font-semibold transition-colors whitespace-nowrap ${
                        config.buttonLocation === loc
                          ? 'bg-white text-slate-950 shadow-sm'
                          : 'text-slate-600 hover:text-slate-900'
                      }`}
                    >
                      {loc}
                    </button>
                  ))}
                </div>
              </div>

              <div className="grid grid-cols-1 gap-4 sm:grid-cols-3">
                <label className="space-y-1.5 text-sm">
                  <span className="flex items-center justify-between text-slate-700 font-medium">
                    <span>Offset X</span>
                    <span className="font-mono text-xs tabular-nums">{config.buttonOffsetX} px</span>
                  </span>
                  <input
                    type="range"
                    min={-400}
                    max={400}
                    step={4}
                    value={config.buttonOffsetX}
                    onChange={(e) => setConfig((prev) => ({ ...prev, buttonOffsetX: Number(e.target.value) }))}
                    className="w-full accent-emerald-700"
                  />
                </label>

                <label className="space-y-1.5 text-sm">
                  <span className="flex items-center justify-between text-slate-700 font-medium">
                    <span>Offset Y</span>
                    <span className="font-mono text-xs tabular-nums">{config.buttonOffsetY} px</span>
                  </span>
                  <input
                    type="range"
                    min={-400}
                    max={400}
                    step={4}
                    value={config.buttonOffsetY}
                    onChange={(e) => setConfig((prev) => ({ ...prev, buttonOffsetY: Number(e.target.value) }))}
                    className="w-full accent-emerald-700"
                  />
                </label>

                <label className="space-y-1.5 text-sm">
                  <span className="block text-slate-700 font-medium">Android KeyCode (31 = C)</span>
                  <input
                    type="number"
                    min={0}
                    max={300}
                    value={config.keybindKeyCode}
                    onChange={(e) =>
                      setConfig((prev) => ({
                        ...prev,
                        keybindKeyCode: Math.max(0, Math.min(300, Number(e.target.value) || 0)),
                      }))
                    }
                    className="w-full rounded-lg border border-slate-200 px-3 py-1.5 font-mono text-xs tabular-nums focus:border-emerald-700 focus:outline-none"
                  />
                </label>
              </div>
            </div>

            <div className="lg:col-span-5 space-y-6">
              <div className="rounded-xl border border-slate-200 bg-white p-6 space-y-4">
                <div>
                  <h3 className="text-sm font-semibold text-slate-900">Button Placement Schematic</h3>
                  <p className="mt-0.5 text-xs text-slate-500">
                    Visualizes configured anchor and offset values relative to the Trade Screen frame.
                  </p>
                </div>

                <div className="relative h-56 w-full rounded-lg border border-slate-300 bg-slate-200/80 p-3">
                  <div className="grid h-full grid-cols-12 gap-2">
                    <div className="col-span-4 rounded border border-slate-300 bg-slate-100 p-2 space-y-1.5">
                      <div className="h-3 w-16 rounded bg-slate-300" />
                      <div className="h-7 rounded bg-slate-200" />
                      <div className="h-7 rounded bg-slate-200" />
                      <div className="h-7 rounded bg-slate-200" />
                    </div>
                    <div className="col-span-8 rounded border border-slate-300 bg-slate-100 p-3 flex flex-col justify-between">
                      <div className="h-3 w-28 rounded bg-slate-300" />
                      <div className="flex items-center justify-center gap-4">
                        <div className="h-10 w-10 rounded border border-slate-300 bg-white" />
                        <div className="h-10 w-10 rounded border border-slate-300 bg-white" />
                        <span className="text-xs font-mono text-slate-400">→</span>
                        <div className="h-10 w-10 rounded border border-slate-300 bg-white" />
                      </div>
                      <div className="grid grid-cols-9 gap-1">
                        {Array.from({ length: 18 }).map((_, i) => (
                          <div key={i} className="h-4 rounded-sm bg-slate-200" />
                        ))}
                      </div>
                    </div>
                  </div>

                  {previewButtonStyle && (
                    <div
                      style={previewButtonStyle}
                      title="Configured Refresh Button Position"
                      className="absolute flex h-9 w-9 items-center justify-center rounded-md border border-emerald-700 bg-slate-900 p-1.5 shadow-sm transition-transform"
                    >
                      <img src="/assets/refresh_icon.png" alt="Refresh button preview" className="h-full w-full object-contain" />
                    </div>
                  )}
                </div>
              </div>

              <div className="rounded-xl border border-slate-200 bg-white p-6 space-y-4">
                <div className="flex items-center justify-between gap-2">
                  <h3 className="text-sm font-semibold text-slate-900 font-mono">config.json</h3>
                  <div className="flex items-center gap-2">
                    <button
                      type="button"
                      onClick={() => copyText('config', configJsonText)}
                      className="inline-flex items-center gap-1.5 rounded-md border border-slate-300 bg-white px-3 py-1.5 text-xs font-medium text-slate-700 hover:bg-slate-50 whitespace-nowrap"
                    >
                      {copiedKey === 'config' ? <Check className="h-3.5 w-3.5 text-emerald-700" /> : <Copy className="h-3.5 w-3.5" />}
                      {copiedKey === 'config' ? 'Copied' : 'Copy'}
                    </button>
                    <button
                      type="button"
                      onClick={downloadConfigJson}
                      className="inline-flex items-center gap-1.5 rounded-md bg-emerald-700 px-3 py-1.5 text-xs font-semibold text-white hover:bg-emerald-800 whitespace-nowrap"
                    >
                      <Download className="h-3.5 w-3.5" aria-hidden="true" />
                      Export JSON
                    </button>
                  </div>
                </div>
                <pre className="max-h-64 overflow-auto rounded-lg border border-slate-200 bg-slate-50 p-3 font-mono text-xs text-slate-800">
                  {configJsonText}
                </pre>
              </div>
            </div>
          </section>
        )}

        {activeTab === 'workflow' && (
          <section className="space-y-8">
            <div className="rounded-xl border border-slate-200 bg-white p-8 space-y-6">
              <div className="flex flex-wrap items-start justify-between gap-4">
                <div className="space-y-1">
                  <h2 className="text-lg font-semibold text-slate-900">
                    GitHub Actions Build &amp; Release Workflow (<span className="font-mono text-sm">build.yml</span>)
                  </h2>
                  <p className="text-sm text-slate-600">
                    Included at both the repository root (<span className="font-mono text-xs">.github/workflows/build.yml</span>)
                    and inside the standalone mod folder (<span className="font-mono text-xs">TradeCycling/.github/workflows/build.yml</span>)
                    to compile <span className="font-mono text-xs">arm64-v8a</span> and package{' '}
                    <span className="font-mono text-xs">trade_cycling-0.1.0-arm64-v8a.levipack</span>.
                  </p>
                </div>

                <div className="flex items-center gap-2 shrink-0">
                  <button
                    type="button"
                    onClick={() => copyText('workflow', activeWorkflowYaml)}
                    disabled={!activeWorkflowYaml}
                    className="inline-flex items-center gap-1.5 rounded-lg border border-slate-300 bg-white px-3 py-2 text-xs font-medium text-slate-700 hover:bg-slate-50 disabled:opacity-50 whitespace-nowrap"
                  >
                    {copiedKey === 'workflow' ? <Check className="h-3.5 w-3.5 text-emerald-700" /> : <Copy className="h-3.5 w-3.5" />}
                    {copiedKey === 'workflow' ? 'Copied' : 'Copy YAML'}
                  </button>
                  <button
                    type="button"
                    onClick={downloadWorkflowYml}
                    disabled={!activeWorkflowYaml}
                    className="inline-flex items-center gap-1.5 rounded-lg bg-emerald-700 px-3 py-2 text-xs font-semibold text-white hover:bg-emerald-800 disabled:opacity-50 whitespace-nowrap"
                  >
                    <Download className="h-3.5 w-3.5" aria-hidden="true" />
                    Download build.yml
                  </button>
                </div>
              </div>

              <div className="flex flex-wrap items-center justify-between gap-4 border-t border-slate-100 pt-5">
                <div className="inline-flex rounded-lg bg-slate-100 p-1">
                  <button
                    type="button"
                    onClick={() => setWorkflowVariant('root')}
                    className={`rounded-md px-3 py-1.5 text-xs font-semibold transition-colors whitespace-nowrap ${
                      workflowVariant === 'root'
                        ? 'bg-white text-slate-950 shadow-sm'
                        : 'text-slate-600 hover:text-slate-900'
                    }`}
                  >
                    Repository Root (.github/workflows/build.yml)
                  </button>
                  <button
                    type="button"
                    onClick={() => setWorkflowVariant('standalone')}
                    className={`rounded-md px-3 py-1.5 text-xs font-semibold transition-colors whitespace-nowrap ${
                      workflowVariant === 'standalone'
                        ? 'bg-white text-slate-950 shadow-sm'
                        : 'text-slate-600 hover:text-slate-900'
                    }`}
                  >
                    Standalone Mod (TradeCycling/.github/workflows/build.yml)
                  </button>
                </div>
                <div className="font-mono text-xs text-slate-500">
                  Runner: ubuntu-latest · NDK 28.2.13676358 · ABI arm64-v8a
                </div>
              </div>

              <pre className="max-h-[540px] overflow-auto rounded-lg border border-slate-200 bg-slate-50 p-5 font-mono text-xs leading-6 text-slate-800">
                {activeWorkflowYaml || 'Loading workflow YAML...'}
              </pre>
            </div>
          </section>
        )}
      </main>
    </div>
  );
}
