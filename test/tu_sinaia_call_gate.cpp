//
// Appels au fil principal interrompus par sa fermeture (sinaia/CallAndWait.h).
//
#include <gtest/gtest.h>

#include <atomic>
#include <chrono>
#include <functional>
#include <future>
#include <memory>
#include <mutex>
#include <stdexcept>
#include <thread>
#include <utility>
#include <vector>

#include "../sinaia/CallAndWait.h"

namespace {

// Taches postees, executees quand le test le decide.
class Queue
{
public:
	void Post (std::function<void ()> task)
	{
		const std::lock_guard<std::mutex> lock (m_mutex);
		m_tasks.push_back (std::move (task));
	}

	bool WaitForOne () const
	{
		for (int i = 0; i < 500; ++i)
		{
			{
				const std::lock_guard<std::mutex> lock (m_mutex);
				if (!m_tasks.empty ())
					return true;
			}
			std::this_thread::sleep_for (std::chrono::milliseconds (10));
		}
		return false;
	}

	void RunAll ()
	{
		std::vector<std::function<void ()>> tasks;
		{
			const std::lock_guard<std::mutex> lock (m_mutex);
			tasks.swap (m_tasks);
		}
		for (auto& task : tasks)
			task ();
	}

private:
	mutable std::mutex                  m_mutex;
	std::vector<std::function<void ()>> m_tasks;
};

} // namespace

TEST (SinaiaCallGate, ResultAndExceptionReachTheCaller)
{
	sinaia::CallGate gate;
	const auto now = [] (auto task) { task (); };
	EXPECT_EQ (gate.Call (now, [] { return 7; }), 7);
	EXPECT_THROW (gate.Call (now, [] { throw std::logic_error ("x"); }), std::logic_error);
}

// Le fil qui ferme n'executera plus rien : l'appelant repart, et la tache restee dans
// la file ne touche plus a rien.
TEST (SinaiaCallGate, ClosingReleasesAWaitingCallerAndDisarmsItsTask)
{
	// Partage avec un fil detache : s'il n'etait pas libere, le test echouerait au lieu
	// de ne jamais finir.
	struct State
	{
		sinaia::CallGate   gate;
		Queue              queue;
		std::atomic<bool>  ran { false };
		std::promise<bool> closed;
	};
	const auto state = std::make_shared<State> ();
	auto closed = state->closed.get_future ();
	std::thread ([state] {
		try
		{
			state->gate.Call ([&] (auto task) { state->queue.Post (task); }, [&] { state->ran = true; });
			state->closed.set_value (false);
		}
		catch (const sinaia::CallGate::Closed&)
		{
			state->closed.set_value (true);
		}
	}).detach ();
	ASSERT_TRUE (state->queue.WaitForOne ());

	state->gate.Close ();
	ASSERT_EQ (closed.wait_for (std::chrono::seconds (3)), std::future_status::ready);
	EXPECT_TRUE (closed.get ());
	state->queue.RunAll ();
	EXPECT_FALSE (state->ran);
}

TEST (SinaiaCallGate, AClosedGateRefusesCallsUntilReopened)
{
	sinaia::CallGate gate;
	gate.Close ();
	bool posted = false;
	const auto now = [&posted] (auto task) { posted = true; task (); };
	EXPECT_THROW (gate.Call (now, [] { return 1; }), sinaia::CallGate::Closed);
	EXPECT_FALSE (posted);
	gate.Open ();
	EXPECT_EQ (gate.Call (now, [] { return 1; }), 1);
}
